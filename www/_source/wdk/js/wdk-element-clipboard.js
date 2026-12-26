(function () {
	"use strict";
	if (window.wdkClipboardInitialized) {
		return;
	}
	window.wdkClipboardInitialized = true;

	document.addEventListener("click", async function (event) {
		var link = event.target.closest("a");
		if (!link) {
			return;
		}
		var clipboard = link.closest(".wdk-clipboard[data-clipboard-target], .wdk-clipboard[data-clipboard-value]");
		if (!clipboard) {
			return;
		}
		event.preventDefault();
		var status = clipboard.querySelector(".wdk-clipboard-status");
		window.clearTimeout(clipboard.wdkClipboardTimer);
		status.textContent = "";
		try {
			var value;
			if (clipboard.hasAttribute("data-clipboard-target")) {
				var input = document.getElementById(clipboard.getAttribute("data-clipboard-target"));
				if (!input) {
					throw new Error("Missing clipboard source");
				}
				value = input.value;
			} else {
				var bytes = Uint8Array.from(atob(clipboard.getAttribute("data-clipboard-value")), function (character) {
					return character.charCodeAt(0);
				});
				value = new TextDecoder("utf-8", {fatal: true}).decode(bytes);
			}
			await navigator.clipboard.writeText(value);
			status.textContent = " " + clipboard.getAttribute("data-clipboard-success");
		} catch (error) {
			status.textContent = " " + clipboard.getAttribute("data-clipboard-error");
		}
		clipboard.wdkClipboardTimer = window.setTimeout(function () {
			status.textContent = "";
		}, 2000); 
	});
}());