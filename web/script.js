
$(function(){
        // Request Bluetooth device
		if (typeof(navigator.bluetooth)!='undefined') {
			output("BLE ready","green");
		} else {
			output("BLE is not available<br>Consider using chrome browser or bluefy app","orange");
		}
		
		device = null;
		server = null;
		service = null;
		
		$('#send_credentials').click(async function(){
			
			let data = JSON.stringify({
				'ssid':$('#ssid').val().trim(),
				'password':$('#password').val().trim()
			});
			let characteristic = await service.getCharacteristic(0xFFF2);
			data = new TextEncoder().encode(data);
			await characteristic.writeValue(data);
			console.log(data);
			output("Credentials sent", "green");
			return false;
		});
		
		$('#connect').click(async function(){
			output("Connecting?", "green");
			try{

				try {
					device = await navigator.bluetooth.requestDevice({
						acceptAllDevices: true,
						optionalServices: [0xFFF0],
					});
				} catch (error) {
					// If there is an error, try to connect without optional services
					device = await navigator.bluetooth.requestDevice({
						acceptAllDevices: true,
					});
				}

				// Connect to the device
				server = await device.gatt.connect();
				output('Device: '+server.device.name+' is connected');
				
				// Get the primary service
				service = await server.getPrimaryService(0xFFF0);
				//output('Main service:<br>'+service.uuid);
				
				characteristic = await service.getCharacteristic(0xFFF1);
				try {
					powerCharacteristic = await service.getCharacteristic(0xFFF3);
					listen(characteristic);
					listen_power(powerCharacteristic);
					
				} catch (error) {//old
					listen_legacy(characteristic);
					output("Legacy firmware detected, update is adviced");
				}
			}catch(e){
				output(e, "green");
			}
			
			return false;
		});
		$(document).on('click', '#startCamera', function(){
			navigator.mediaDevices.getUserMedia({ video: { facingMode: 'environment', zoom: 0.5 } })
				.then(function(stream) {
					var video = document.getElementById('videoElement');
					video.srcObject = stream;
				})
				.catch(function(err) {
					console.log('Error: ' + err);
				});
			return false;
		});
		window.addEventListener("resize", function(){
			window.resizeTo(420, 500);
	});				
});
async function output(message, color=''){
	const now = new Date();
	const timeString = `${String(now.getHours()).padStart(2, '0')}:${String(now.getMinutes()).padStart(2, '0')}:${String(now.getSeconds()).padStart(2, '0')}`;
	$('.status').prepend('<div class="message '+color+'">'+timeString+' '+message+'</div>');
}
async function write(characteristic, value){
	var dataToWrite = new TextEncoder().encode(value);
	await characteristic.writeValue(dataToWrite);
	output("Written: "+value);
}
async function read(characteristic){
	value = await characteristic.readValue();
	decodedValue = new TextDecoder().decode(value);
	output("Read: "+decodedValue);
}
function decodeBLEChunksWithIndex(chunks) {
  const totalBytes = 1248;
  const raw = new Uint8Array(totalBytes);
  
  // Initialize array for 6 chunks
  const chunkArray = new Array(6);

  // Put chunks into their proper index positions
  chunks.forEach(chunk => {
    const index = chunk[0]; // The first byte is the index
    chunkArray[index] = chunk.slice(1); // Store chunk data at the correct index
  });

  // Now concatenate the chunks in order
  let offset = 0;
  chunkArray.forEach((chunkData) => {
    raw.set(chunkData, offset);
    offset += chunkData.length;
  });

  // Decode the raw data into floats
  const floats = [];
  let bitPos = 0;
  for (let i = 0; i < 768; i++) {
    let val = 0;
    for (let b = 0; b < 13; b++) {
      const byteIndex = Math.floor(bitPos / 8);
      const bitOffset = 7 - (bitPos % 8);
      const bit = (raw[byteIndex] >> bitOffset) & 1;
      val = (val << 1) | bit;
      bitPos++;
    }
    floats.push((val - 1000) / 10);
  }

  return floats;
}
let chunks = new Array(6);
let power = 0;
async function listen(characteristic){
	characteristic.addEventListener('characteristicvaluechanged', async (event) => {
		const value = event.target.value;
		chunks[value.getUint8(0)]=new Uint8Array(value.buffer);
		if(value.getUint8(0)==5){
			const floats = decodeBLEChunksWithIndex(chunks);
			console.log(floats);
			decodeThermalData(floats);
			if (power > 110) {
				$("#textdata").append("<div style='color:gray'>Pwr: <span style='color:lime'>ext</span></div>");
			} else {
				$("#textdata").append("<div style='color:gray'>Pwr: " + power.toFixed(1) + "%</div>");
			}
		}
	});

	await characteristic.startNotifications();	
}
async function listen_power(characteristic){
	characteristic.addEventListener('characteristicvaluechanged', async (event) => {
		const value = event.target.value;
		power = new TextDecoder().decode(value);
	});
	await characteristic.startNotifications();	
}
var batches_combined = Array(768).fill(20);
async function listen_legacy(characteristic){
	characteristic.addEventListener('characteristicvaluechanged', async (event) => {
		value = await characteristic.readValue();
		decodedValue = new TextDecoder().decode(value);
		//console.log(decodedValue);
		try{
			let data = JSON.parse(decodedValue);
			
			if (data.batch >= 0 && data.batch < 12) {
				let startIndex = data.batch * 64;
				let endIndex = startIndex + 64;

				batches_combined = [
					...batches_combined.slice(0, startIndex),
					...data.sensor,
					...batches_combined.slice(endIndex)
				];
			}
			if(data.batch==11){
				decodeThermalData(batches_combined);
				if(data.power>110){
					$("#textdata").append("<div style='color:gray'>Pwr: <span style='color:lime'>ext</span></div>");
				}else{
					$("#textdata").append("<div style='color:gray'>Pwr: "+data.power+"%</div>");
				}
			}
			
		}catch(e){
			console.log(e);
		}			
	});
	await characteristic.startNotifications();	
}
const camColors = ["#480078","#400078","#400078","#400078","#400080","#380080","#380080","#380080","#380080","#300080","#300080","#300080","#280080","#280080","#280080","#280080","#200080","#200080","#200080","#180080","#180080","#180088","#180088","#100088","#100088","#100088","#080088","#080088","#080088","#000088","#000088","#000088","#000088","#000088","#000488","#000488","#000888","#000c90","#000c90","#001090","#001490","#001490","#001890","#001c90","#001c90","#002090","#002490","#002890","#002890","#002c90","#003090","#003090","#003490","#003890","#003c98","#003c98","#004098","#004498","#004898","#004898","#004c98","#005098","#005498","#005898","#005898","#005c98","#006098","#006498","#006498","#006898","#006c98","#0070a0","#0074a0","#0078a0","#0078a0","#007ca0","#0080a0","#0084a0","#0088a0","#008ca0","#008ca0","#0090a0","#0094a0","#0098a0","#009ca0","#00a0a0","#00a4a0","#00a4a0","#00a8a0","#00a8a0","#00aca0","#00aca0","#00ac98","#00ac98","#00ac98","#00ac90","#00ac90","#00ac90","#00ac88","#00b088","#00b088","#00b080","#00b080","#00b078","#00b078","#00b078","#00b070","#00b470","#00b470","#00b468","#00b468","#00b468","#00b460","#00b460","#00b458","#00b858","#00b858","#00b850","#00b850","#00b850","#00b848","#00b848","#00b840","#00bc40","#00bc40","#00bc38","#00bc38","#00bc30","#00bc30","#00bc30","#00bc28","#00bc28","#00c020","#00c020","#00c020","#00c018","#00c018","#00c010","#00c010","#00c008","#00c408","#00c408","#00c400","#00c400","#00c400","#00c400","#08c400","#08c400","#08c800","#10c800","#10c800","#18c800","#18c800","#20c800","#20c800","#28c800","#28cc00","#30cc00","#30cc00","#38cc00","#38cc00","#38cc00","#40cc00","#40cc00","#48cc00","#48d000","#50d000","#50d000","#58d000","#58d000","#60d000","#60d000","#68d000","#68d400","#70d400","#70d400","#78d400","#78d400","#80d400","#80d400","#88d400","#88d800","#90d800","#90d800","#98d800","#98d800","#a0d800","#a8d800","#a8d800","#b0dc00","#b0dc00","#b8dc00","#b8dc00","#c0dc00","#c0dc00","#c8dc00","#c8dc00","#d0dc00","#d0e000","#d8e000","#d8dc00","#d8d800","#d8d400","#d8d000","#d8d000","#e0cc00","#e0c800","#e0c400","#e0c000","#e0bc00","#e0b800","#e0b400","#e0b000","#e0ac00","#e0a800","#e0a400","#e0a000","#e09c00","#e09800","#e09400","#e09000","#e08c00","#e88800","#e88400","#e88000","#e87c00","#e87800","#e87400","#e87000","#e86c00","#e86800","#e86400","#e86000","#e85c00","#e85800","#e85400","#e85000","#e84c00","#e84800","#f04400","#f04000","#f03c00","#f03800","#f03400","#f03000","#f02c00","#f02800","#f02000","#f01c00","#f01800","#f01400","#f01000","#f00c00","#f00800","#f00400","#f80000"];
let lowTemp = 0;
let highTemp = 30;
let kFast = 1;
let kSlow = 0.2;

function hexToRgb(hex) {
  const bigint = parseInt(hex.substr(1), 16);
  const r = (bigint >> 16) & 255;
  const g = (bigint >> 8) & 255;
  const b = bigint & 255;
  return { r, g, b };
}
function colorMap(temp) {
  let lum;
  if (temp <= lowTemp) {
    lum = 0;
  } else if (temp >= highTemp) {
    lum = 1;
  } else {
    lum = (temp - lowTemp) / (highTemp - lowTemp);
  }
  let index = Math.round(lum * (camColors.length - 1));
  return camColors[index];
}
function adjustLimits(low, high) {
  let k;
  let spread = highTemp - lowTemp;
  k = low < lowTemp ? kFast : spread > 10 ? kSlow : 0;
  lowTemp = lowTemp - k * (lowTemp - low);
  k = high > highTemp ? kFast : spread > 10 ? kSlow : 0;
  highTemp = highTemp - k * (highTemp - high);
}
function decodeThermalData(data){
	$("#heatmap").html("");
	$("#textdata").html("");
	var canvas = document.createElement('canvas');
	canvas.width = 32;
	canvas.height = 24;
	document.getElementById('heatmap').appendChild(canvas);
	var ctx = canvas.getContext('2d');
	if(Math.max(...data)<600)adjustLimits(Math.min(...data), Math.max(...data));
	
	$("#textdata").append("<div style='color:pink'>Max: "+Math.max(...data).toFixed(1)+"</div>");
	$("#textdata").append("<div style='color:white'>Mid: "+((parseFloat(data[399])+parseFloat(data[400])+parseFloat(data[431])+parseFloat(data[432]))/4).toFixed(1)+"</div>");
	$("#textdata").append("<div style='color:lightblue'>Min: "+Math.min(...data).toFixed(1)+"</div>");
	
	//data = interpolateImage(data, 32, 24, 85, 64);
	const imageData = ctx.createImageData(32, 24);

	for (let i = 0; i < 768; i++) {
	  const color = hexToRgb(colorMap(data[i]));
	  imageData.data[i * 4] = color.r; // Red
	  imageData.data[i * 4 + 1] = color.g; // Green
	  imageData.data[i * 4 + 2] = color.b; // Blue
	  imageData.data[i * 4 + 3] = 255; // Alpha
	}
	ctx.putImageData(imageData, 0, 0);
}
function interpolateImage(src, srcRows, srcCols, destRows, destCols) {
	let dest = Array(destRows*destCols);
	const muX = (srcCols - 1.0) / (destCols - 1.0);
	const muY = (srcRows - 1.0) / (destRows - 1.0);
 
	for (let yIdx = 0; yIdx < destRows; yIdx++) {
		for (let xIdx = 0; xIdx < destCols; xIdx++) {
			const x = Math.floor(xIdx * muX);
			const y = Math.floor(yIdx * muY);
			const adjacents2d = getAdjacents2d(src, srcRows, srcCols, x, y);
			const fracX = xIdx * muX - x;
			const fracY = yIdx * muY - y;
			const out = bicubicInterpolate(adjacents2d, fracX, fracY);

			if (xIdx < 0 || xIdx >= destCols) break;
			if (yIdx < 0 || yIdx >= destRows) break;
			dest[yIdx * destRows + xIdx] = out;
		}
	}
	return dest;
}
function cubicInterpolate(p, x) {
  const r = parseFloat(p[1]) + (0.5 * x * (parseFloat(p[2]) - parseFloat(p[0]) + x*(2.0*parseFloat(p[0]) - 5.0*parseFloat(p[1]) + 4.0*parseFloat(p[2]) - parseFloat(p[3]) + x*(3.0*(parseFloat(p[1]) - parseFloat(p[2])) + parseFloat(p[3]) - parseFloat(p[0])))));
  return r;
}
function bicubicInterpolate(p, x, y) {
  const arr = [0, 0, 0, 0];
  arr[0] = cubicInterpolate(p.slice(0, 4), x);
  arr[1] = cubicInterpolate(p.slice(4, 8), x);
  arr[2] = cubicInterpolate(p.slice(8, 12), x);
  arr[3] = cubicInterpolate(p.slice(12, 16), x);
  return cubicInterpolate(arr, y);
}
function getAdjacents2d(src, rows, cols, x, y) {
  let dest = new Array(16);
  for (let deltaY = -1; deltaY < 3; deltaY++) {
	for (let deltaX = -1; deltaX < 3; deltaX++) {
		dest[4 * (deltaY+1)+deltaX + 1] = getPoint(src, rows, cols, x + deltaX, y + deltaY);
	}
  }
  return dest;
}
function getPoint(p, rows, cols, x, y) {
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x >= cols) x = cols - 1;
  if (y >= rows) y = rows - 1;
  return parseFloat(p[y * cols + x]);
}
