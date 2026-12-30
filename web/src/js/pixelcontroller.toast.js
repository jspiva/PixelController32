/*-------------------------------------------------------------------------
pixelcontroller.toast.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {

    pc.Toast = function(elementId) {
        this.element = document.getElementById(elementId);
    };

    pc.Toast.prototype = {
        showSuccess: function(message) {
            this._show(message, "success");
        },

        showWarning: function(message) {
            this._show(message, "warning");
        },

        showError: function(message) {
            this._show(message, "error");
        },

        _show: function(message, variant) {
            var navbar = document.getElementById("navbar");
            if (navbar) {
                this.element.style.top = Math.max(0, navbar.getBoundingClientRect().bottom) + "px";
            }

            var toastElement = document.createElement("div");
            toastElement.className = "toast " + variant;
            toastElement.setAttribute("role", variant === "error" ? "alert" : "status");
            toastElement.setAttribute("aria-live", variant === "error" ? "assertive" : "polite");
            toastElement.setAttribute("aria-atomic", "true");

            var toastBody = document.createElement("div");
            toastBody.className = "toast-body d-flex align-items-center justify-content-between";

            var messageElement = document.createElement("span");
            messageElement.textContent = message;
            toastBody.appendChild(messageElement);

            var closeButton = document.createElement("button");
            closeButton.type = "button";
            closeButton.className = "btn-close ms-3";
            closeButton.setAttribute("data-bs-dismiss", "toast");
            closeButton.setAttribute("aria-label", "Close");
            toastBody.appendChild(closeButton);

            toastElement.appendChild(toastBody);
            this.element.appendChild(toastElement);

            toastElement.addEventListener("hidden.bs.toast", function() {
                toastElement.remove();
            }, { once: true });

            new bootstrap.Toast(toastElement, {
                autohide: true,
                delay: 4000
            }).show();
        }
    };

}(window.pc = window.pc || {}, jQuery));