<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
	<meta name="google" value="notranslate">
    <meta name="viewport" content="width=device-width, initial-scale=1, minimum-scale=1, maximum-scale=1">
	<meta http-equiv="Cache-Control" content="no-cache, no-store, must-revalidate">
    <meta http-equiv="Pragma" content="no-cache">
    <meta http-equiv="Expires" content="0">
    
	<script type="text/javascript" src="jquery.js"></script>
	<script src="script.js?v=<?=time()?>"></script> 
    <title>June Thermal v2</title>
	<link rel="stylesheet" href="style.css?v=<?=time()?>"/>
</head>
<body>
	<h1>June Thermal v2</h1>
	<div class="actions options">
		<input id="connect" type="button" value="Connect"/>
		<input id="startCamera" type="button" value="Start camera"/>
	</div>
	<div class="text options">
		<div>
			<div class="result">
				<div id="heatmap_wrap">
					<video id="videoElement" playsinline autoplay></video>
					<div id="heatmap"></div>
				</div>
				<div id="textdata">
					<div class="offline">Device<br>Offline</div>
				</div>
			</div>
		</div>
	</div>
    <div class="credentials options">
		<div class="label">WiFi credentials</div>
		<div>
			<input id="ssid" type="text" value="" placeholder="ssid"/>
			<input id="password" type="password" value="" placeholder="password"/>
		</div>
		<input id="send_credentials" type="button" value="Send"/>
	</div>
	<div class="options">
		<div class="status"></div>
	</div>
</body>
</html>