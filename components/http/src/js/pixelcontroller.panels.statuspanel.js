/*-------------------------------------------------------------------------
pixelcontroller.panels.statuspanel.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.StatusPanel = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            spinner: "pc-panel-status-spinner",
            freeHeap: "pc-panel-status-freeHeap",
            chipVersion: "pc-panel-status-chipVersion",
            sdkVersion: "pc-panel-status-sdkVersion",
        }

        /// <field name="spinner" type="Object">The spinner object for this class.</field>
        this.spinner = {}

        // Initialize this class
        this.init();
    };

    pc.StatusPanel.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Locate the spinner
            this.spinner = document.getElementById(this.elementIds.spinner);

            // Set event handlers
            $(this.element).on("show.bs.collapse", function(e) {
                pc.panels.statusPanel.onShow(e)
            });
            $(this.element).on("hide.bs.collapse", function(e){
                pc.panels.statusPanel.onHide(e)
            });

        },

        refresh: function(){
            /// <summary>Refresh the data.</summary>

            // Start the refresh
            this.onRefreshBegin();

            // Make an ajax call to get the status
            $.ajax({
                url: pc.baseUrl + "/api/device", //"api/device",
                type: "GET",
                crossdomain: true,
                context: this,
                dataType: "json",
                accepts: "application/json",
                success: function(data){

                    // Set the data
                    var element = document.getElementById(this.elementIds.freeHeap);
                    if (element != null){
                        element.innerHTML = data.FreeHeap.toLocaleString();
                        element.classList.remove("placeholder");
                    }

                    var element = document.getElementById(this.elementIds.chipVersion);
                    if (element != null){
                        element.innerHTML = data.ChipRevision;
                        element.classList.remove("placeholder");
                    }

                    var element = document.getElementById(this.elementIds.sdkVersion);
                    if (element != null){
                        element.innerHTML = data.SDKVersion;
                        element.classList.remove("placeholder");
                    }
                    
                },
                complete: function(){
                    this.onRefreshEnd();
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error: " + errorThrown);
                }
            });

            

        },

        onShow: function(e){
            /// <summary>Event handler for when the panel is shown.</summary>

            // Set the active panel
            pc.panels.activePanel = pc.panels.statusPanel;

            // Refresh the data
            this.refresh();
        },

        onHide: function(e){
            /// <summary>Event handler for when the panel is hidden.</summary>

        },

        onRefreshBegin: function() {
            // <summary>Raises the RefreshBegin even on the panel.</summary>

            // Show the spinner
            this.spinner.hidden = false;

            // Raise the event
            this.raiseEvent("StatusPanel.RefreshBegin");
        },
        
        onRefreshEnd: function() {
            // <summary>Raises the RefreshEnd even on the panel.</summary>

            // Hide the spinner
            this.spinner.hidden = true;

            // Raise the event
            this.raiseEvent("StatusPanel.RefreshEnd");
        },

        onClearBegin: function() {
            // <summary>Raises the ClearBegin even on the panel.</summary>

            // Raise the event
            this.raiseEvent("StatusPanel.ClearBegin");
        },

        onClearEnd: function() {
            // <summary>Raises the ClearEnd even on the panel.</summary>

            // Raise the event
            this.raiseEvent("StatusPanel.ClearEnd");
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