/*-------------------------------------------------------------------------
pixelcontroller.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    /// <field name="elementIds" type="Object">Access to all the element id's.</field>
    pc.elementIds = {
        navbar: "pc-navbar",
        panels: "pc-panels",
        toast: "pc-toast"
    }

    /// <field name="idPrefix" type="Object">Access to all the id prefixes.</field>
    pc.idPrefix = {

    }

    /// <field name="panels" type="Object">The panels object.</field>
    pc.navbar = {};

    /// <field name="panels" type="Object">The panels object.</field>
    pc.panels = {};

    /// <field name="panels" type="Object">Base url to direct ajax request while testing.</field>
    pc.baseUrl = ""

    pc.init = function() {

        // Render anything that needs to be rendered
        pc.render(); 

        // Create the child objects
        pc.panels = new pc.Panels(pc.elementIds.panels);
        pc.panels.init();
        pc.toast = new pc.Toast(pc.elementIds.toast);
        pc.navbar = new pc.NavBar(pc.elementIds.navbar);
        pc.navbar.init();
 
    }

    pc.render = function() {
        // If bootstrap isn't loaded, skip initializing its widgets
        if (typeof bootstrap === 'undefined') {
            return;
        }

        // Enable any popovers
        var popoverTriggerList = document.querySelectorAll('[data-bs-toggle="popover"]')
        var popoverList = [...popoverTriggerList].map(popoverTriggerEl => new bootstrap.Popover(popoverTriggerEl))

        // Enable any tooltips
        var tooltipTriggerList = document.querySelectorAll('[data-bs-toggle="tooltip"]')
        var tooltipList = [...tooltipTriggerList].map(tooltipTriggerEl => new bootstrap.Tooltip(tooltipTriggerEl))
    }

    pc.raiseEvent = function(eventName, eventArguments) {
        /// <summary>Raise an event.</summary>
        /// <param name="eventName" type="String">The name of the event to raise.</param>
        /// <param name="eventArguments" type="Object">The arguments to pass to the event.</param>

        // Create the event and raise it
        var event = new CustomEvent(eventName, eventArguments);
        document.dispatchEvent(event);

    }

}(window.pc = window.pc || {}, jQuery));