/*-------------------------------------------------------------------------
pixelcontroller.panels.testpanel.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.TestPanel = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            spinner: "pc-panel-test-spinner"
        }

        /// <field name="spinner" type="Object">The spinner object for this class.</field>
        this.spinner = {}

        // Initialize this class
        this.init();
    };

    pc.TestPanel.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Locate the spinner
            this.spinner = document.getElementById(this.elementIds.spinner);

            // Set event handlers
            $(this.element).on("show.bs.collapse", function(e) {
                pc.panels.testPanel.onShow(e)
            });
            $(this.element).on("hide.bs.collapse", function(e){
                pc.panels.testPanel.onHide(e)
            });
        },

        onShow: function(context){
            /// <summary>Event handler for when the panel is shown.</summary>

            // Set the active panel
            pc.panels.activePanel = pc.panels.testPanel;
        },

        onHide: function(context){
            /// <summary>Event handler for when the panel is hidden.</summary>

        },

        onRefreshBegin: function() {
            // <summary>Raises the RefreshBegin even on the panel.</summary>

            // Show the spinner
            this.spinner.hidden = false;

            // Raise the event
            this.raiseEvent("TestPanel.RefreshBegin");
        },
        
        onRefreshEnd: function() {
            // <summary>Raises the RefreshEnd even on the panel.</summary>

            // Hide the spinner
            this.spinner.hidden = true;

            // Raise the event
            this.raiseEvent("TestPanel.RefreshEnd");
        },

        onClearBegin: function() {
            // <summary>Raises the ClearBegin even on the panel.</summary>

            // Raise the event
            this.raiseEvent("TestPanel.ClearBegin");
        },

        onClearEnd: function() {
            // <summary>Raises the ClearEnd even on the panel.</summary>

            // Raise the event
            this.raiseEvent("TestPanel.ClearEnd");
        },
        
        raiseEvent: function(eventName, eventArguments){
            /// <summary>Raises an event on the panel.</summary>
            /// <param name="eventName" type="String">The name of the event to raise.</param>
            /// <param name="eventArguments" type="Object">The arguments to pass to the event.</param>

            // Raise the event
            pc.raiseEvent(eventName, eventArguments);
        }
    };

}(window.pc = window.pc || {} , jQuery));