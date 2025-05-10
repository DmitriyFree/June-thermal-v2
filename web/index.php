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
    <div <?=$_GET['wifi']?'':'style="display:none"'?> class="credentials options">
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
	<!-- Yandex.Metrika counter -->
	<script type="text/javascript" >
	   (function(m,e,t,r,i,k,a){m[i]=m[i]||function(){(m[i].a=m[i].a||[]).push(arguments)};
	   m[i].l=1*new Date();
	   for (var j = 0; j < document.scripts.length; j++) {if (document.scripts[j].src === r) { return; }}
	   k=e.createElement(t),a=e.getElementsByTagName(t)[0],k.async=1,k.src=r,a.parentNode.insertBefore(k,a)})
	   (window, document, "script", "https://mc.yandex.ru/metrika/tag.js", "ym");

	   ym(99830437, "init", {
			clickmap:true,
			trackLinks:true,
			accurateTrackBounce:true,
			webvisor:true
	   });
	</script>
	<noscript><div><img src="https://mc.yandex.ru/watch/99830437" style="position:absolute; left:-9999px;" alt="" /></div></noscript>
	<!-- /Yandex.Metrika counter -->
</body>
</html>