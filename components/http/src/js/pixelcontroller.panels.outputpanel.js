/*-------------------------------------------------------------------------
pixelcontroller.panels.outputpanel.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.OutputPanel = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            spinner: "pc-panel-output-spinner",
            muxcount: "pc-panel-output-muxcount",
            channelCount: "pc-panel-output-channelcount",
            table: "pc-panel-output-table"
        }

        /// <field name="spinner" type="Object">The spinner object for this class.</field>
        this.spinner = {}

        // Initialize this class
        this.init();
    };

    pc.OutputPanel.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Locate the spinner
            this.spinner = document.getElementById(this.elementIds.spinner);

            var self = this;

            // Set event handlers
            $(this.element).on("show.bs.collapse", function(e) {
                pc.panels.outputPanel.onShow(e)
            });
            $(this.element).on("hide.bs.collapse", function(e){
                pc.panels.outputPanel.onHide(e)
            });

            document.getElementById(this.elementIds.muxcount).addEventListener("change", function(){
                self.saveOptions();
            });
            document.getElementById(this.elementIds.channelCount).addEventListener("change", function(){
                self.saveOptions();
            });
        },

        refresh: function(){
            /// <summary>Refresh the data.</summary>

            // Start the refresh
            this.onRefreshBegin();

             // Read the data
             $.ajax({
                url: pc.baseUrl + "/api/setting/output",
                type: "GET",
                crossdomain: true,
                context: this,
                dataType: "json",
                accepts: "application/json",
                success: function(data){
                    this.refreshData(data);
                },
                complete: function(){
                    this.onRefreshEnd();
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error: " + errorThrown);
                }
            });
        },

        refreshData: function(data){
            /// <summary>Refresh the data in the panel.</summary>
            /// <param name="data" type="Object">The data to refresh the panel with.</param>

            // Clear the table
            this.clear();

            // Get the table
            var table = document.getElementById(this.elementIds.table);
            var tbody = table.getElementsByTagName("tbody")[0];

            // Read the root pieces of data
            var channelCount = data.channelCount;
            var muxCount = data.muxCount;
            var outputs = data && data.outputs && typeof data.outputs === "object" ? data.outputs : {};

            // Set the values of the input tags
            document.getElementById(this.elementIds.muxcount).value = muxCount;
            document.getElementById(this.elementIds.channelCount).value = channelCount;
            var self = this;

            // Loop through the muxes
            for(var muxIndex = 1; muxIndex <= muxCount; muxIndex++){

                // Loop through the channels
                for(var channelIndex = 0; channelIndex < channelCount; channelIndex++){
                  
                    // Create the output index
                    var outputIndex = (muxIndex * 10) + channelIndex;
                    var outputKey = String(outputIndex);
                    var outputData = outputs[outputKey] || outputs[outputIndex] || {};

                    // Get the values for the output from the new grouped structure.
                    var enable = outputData.enable;
                    var length = outputData.length;
                    var offset = outputData.offset;

                    // Create a new row
                    var row = document.createElement("tr");

                    // Create a new cell output index
                    var indexCell = document.createElement("th");
                    indexCell.scope = "row";
                    indexCell.innerHTML = outputIndex;
                    row.appendChild(indexCell);

                    // Enable cell (input)
                    var enableCell = document.createElement("td");
                    var enableInput = document.createElement("input");
                    enableInput.type = "checkbox";
                    enableInput.checked = !!enable;
                    enableInput.className = "form-check-input";
                    enableCell.appendChild(enableInput);
                    row.appendChild(enableCell);

                    // Length cell (input)
                    var lengthCell = document.createElement("td");
                    var lengthInput = document.createElement("input");
                    lengthInput.type = "number";
                    lengthInput.value = length;
                    lengthInput.className = "form-control form-control-sm";
                    lengthCell.appendChild(lengthInput);
                    row.appendChild(lengthCell);

                    // Offset cell (input)
                    var offsetCell = document.createElement("td");
                    var offsetInput = document.createElement("input");
                    offsetInput.type = "number";
                    offsetInput.value = offset;
                    offsetInput.className = "form-control form-control-sm";
                    offsetCell.appendChild(offsetInput);
                    row.appendChild(offsetCell);

                    // Add the row to the table body
                    row.dataset.outputId = outputIndex;
                    row.addEventListener("change", function(){
                        self.saveOutput(this);
                    });
                    tbody.appendChild(row);

                }
            }
        },

        saveOptions: function(){
            var muxCount = Number(document.getElementById(this.elementIds.muxcount).value);
            var channelCount = Number(document.getElementById(this.elementIds.channelCount).value);

            if (!Number.isInteger(muxCount) || muxCount < 1 || muxCount > 8
                || !Number.isInteger(channelCount) || channelCount < 1 || channelCount > 4) {
                pc.toast.showError("Invalid output options");
                return;
            }

            var self = this;
            $.ajax({
                url: pc.baseUrl + "/api/setting/output",
                type: "PUT",
                crossdomain: true,
                contentType: "application/json",
                data: JSON.stringify({
                    muxCount: muxCount,
                    channelCount: channelCount
                }),
                success: function(){
                    pc.toast.showSuccess("Output options saved");
                    self.refresh();
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error saving output options: " + errorThrown);
                    pc.toast.showError("Failed to save output options");
                    self.refresh();
                }
            });
        },

        saveOutput: function(row){
            var outputId = row.dataset.outputId;
            var length = Number(row.cells[2].querySelector("input").value);
            var offset = Number(row.cells[3].querySelector("input").value);

            if (!Number.isInteger(length) || length < 1 || length > 65535
                || !Number.isInteger(offset) || offset < 0 || offset > 65535) {
                pc.toast.showError("Invalid output settings");
                this.refresh();
                return;
            }

            var outputs = {};
            outputs[outputId] = {
                enable: row.cells[1].querySelector("input").checked ? 1 : 0,
                length: length,
                offset: offset
            };

            var self = this;
            $.ajax({
                url: pc.baseUrl + "/api/setting/output",
                type: "PUT",
                crossdomain: true,
                contentType: "application/json",
                data: JSON.stringify({ outputs: outputs }),
                success: function(){
                    pc.toast.showSuccess("Output settings saved");
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error saving output settings: " + errorThrown);
                    pc.toast.showError("Failed to save output settings");
                    self.refresh();
                }
            });
        },

        onShow: function(e){
            /// <summary>Event handler for when the panel is shown.</summary>

            // Set the active panel
            pc.panels.activePanel = pc.panels.outputPanel;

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
            this.raiseEvent("OutputPanel.RefreshBegin");
        },
        
        onRefreshEnd: function() {
            // <summary>Raises the RefreshEnd even on the panel.</summary>

            // Hide the spinner
            this.spinner.hidden = true;

            // Raise the event
            this.raiseEvent("OutputPanel.RefreshEnd");
        },

        onClearBegin: function() {
            // <summary>Raises the ClearBegin even on the panel.</summary>

            // Raise the event
            this.raiseEvent("OutputPanel.ClearBegin");
        },

        clear: function(){
            /// <summary>Clear the data from the panel.</summary>

            // Raise the event
            this.onClearBegin();

            // Clear the values
            document.getElementById(this.elementIds.muxcount).innerHTML = "";
            document.getElementById(this.elementIds.channelCount).innerHTML = "";

            // Clear the table
            var table = document.getElementById(this.elementIds.table);
            var tbody = table.getElementsByTagName("tbody")[0];
            tbody.innerHTML = "";

            // Raise the event
            this.onClearEnd();

        },

        onClearEnd: function() {
            // <summary>Raises the ClearEnd even on the panel.</summary>

            // Raise the event
            this.raiseEvent("OutputPanel.ClearEnd");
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