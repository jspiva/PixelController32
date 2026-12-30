/*-------------------------------------------------------------------------
pixelcontroller.panels.inputpanel.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.InputPanel = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            spinner: "pc-panel-input-spinner",
            length: "pc-panel-input-length",
            table: "pc-panel-input-table"
        }

        /// <field name="spinner" type="Object">The spinner object for this class.</field>
        this.spinner = {}

        // Initialize this class
        this.init();
    };

    pc.InputPanel.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Locate the spinner
            this.spinner = document.getElementById(this.elementIds.spinner);           

            var self = this;

            // Set event handlers
            $(this.element).on("show.bs.collapse", function(e) {
                pc.panels.inputPanel.onShow(e)
            });
            $(this.element).on("hide.bs.collapse", function(e){
                pc.panels.inputPanel.onHide(e)
            });
            document.getElementById(this.elementIds.length).addEventListener("change", function(){
                self.saveOptions();
            });
        },

        refresh: function(){
            /// <summary>Refresh the data.</summary>

            // Start the refresh
            this.onRefreshBegin();

             // Read the data
             $.ajax({
                url: pc.baseUrl + "/api/setting/input",  //"api/setting/input", 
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
            /// <summary>Refresh the data with the given data.</summary>
            /// <param name="data" type="Object">The data to refresh the panel with.</param>

            // Clear the table
            this.clear();

            // Get the table
            var table = document.getElementById(this.elementIds.table);
            var tbody = table.getElementsByTagName("tbody")[0];

            // The GET API returns the input collection under a root "inputs" object.
            var inputs = data && data.inputs && typeof data.inputs === "object" ? data.inputs : {};
            var inputsLength = Number(data && data.inputsLength ? data.inputsLength : Object.keys(inputs).length);
            document.getElementById(this.elementIds.length).value = inputsLength;
            var self = this;


            // Add a row to the input table for each input
            for (var inputIndex = 0; inputIndex < inputsLength; inputIndex++){
                var inputKey = String(inputIndex);
                var inputData = inputs[inputKey] || inputs[inputIndex] || {};

                // Get the values for the input from the nested object.
                var length = inputData.length;
                var offset = inputData.offset;
                var listenerType = inputData.listener;
                var listenerId = inputData.listenerId;

                // Create a new row
                var row = document.createElement("tr");

                // Create a new cell input index
                var indexCell = document.createElement("td");
                indexCell.scope = "col";
                indexCell.innerHTML = inputIndex;
                row.appendChild(indexCell);

                // Create a new cell input listenerId
                var listenerIdCell = document.createElement("td");
                var listenerIdInput = document.createElement("input");
                listenerIdCell.scope = "col";
                listenerIdInput.type = "number";
                listenerIdInput.value = listenerId == null ? "" : listenerId;
                listenerIdInput.className = "form-control form-control-sm";

                // Create a new cell input listenerType
                var listenerTypeCell = document.createElement("td");
                var listenerTypeInput = document.createElement("select");
                listenerTypeCell.scope = "col";
                listenerTypeInput.className = "form-select form-select-sm";
                var e131Option = document.createElement("option");
                e131Option.value = "2";
                e131Option.textContent = "E1.31";
                listenerTypeInput.appendChild(e131Option);
                var ddpOption = document.createElement("option");
                ddpOption.value = "1";
                ddpOption.textContent = "DDP";
                listenerTypeInput.appendChild(ddpOption);
                listenerTypeInput.value = Number(listenerType) === 1 ? "1" : "2";
                listenerIdInput.disabled = listenerTypeInput.value !== "2";
                listenerTypeInput.addEventListener("change", function(){
                    this.closest("tr").cells[2].querySelector("input").disabled = this.value !== "2";
                });
                listenerTypeCell.appendChild(listenerTypeInput);
                row.appendChild(listenerTypeCell);

                // Append the listener ID cell to the row (Done down here so the listener type can control its disabled state)
                listenerIdCell.appendChild(listenerIdInput);
                row.appendChild(listenerIdCell);

                // Length cell (input)
                var lengthCell = document.createElement("td");
                var lengthInput = document.createElement("input");
                lengthCell.scope = "col";
                lengthInput.type = "number";
                lengthInput.value = length == null ? "" : length;
                lengthInput.className = "form-control form-control-sm";
                lengthCell.appendChild(lengthInput);
                row.appendChild(lengthCell);

                // Create a new cell input offset
                var offsetCell = document.createElement("td");
                var offsetInput = document.createElement("input");
                offsetCell.scope = "col";
                offsetInput.type = "number";
                offsetInput.value = offset == null ? "" : offset;
                offsetInput.className = "form-control form-control-sm";
                offsetCell.appendChild(offsetInput);
                row.appendChild(offsetCell);

                // Add the row to the table body
                row.dataset.inputIndex = inputIndex;
                row.addEventListener("change", function(){
                    self.saveInput(this);
                });
                tbody.appendChild(row);
            }
        },

        saveOptions: function(){
            var lengthInput = document.getElementById(this.elementIds.length);
            var inputsLength = Number(lengthInput.value);

            if (!Number.isInteger(inputsLength) || inputsLength < 1 || inputsLength > 33) {
                pc.toast.showError("Input count must be between 1 and 33");
                this.refresh();
                return;
            }

            var self = this;
            $.ajax({
                url: pc.baseUrl + "/api/setting/input",
                type: "PUT",
                crossdomain: true,
                contentType: "application/json",
                data: JSON.stringify({ inputsLength: inputsLength }),
                success: function(){
                    pc.toast.showSuccess("Input options saved");
                    self.refresh();
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error saving input length: " + errorThrown);
                    pc.toast.showError("Failed to save input options");
                    self.refresh();
                }
            });
        },

        saveInput: function(row){
            var inputIndex = row.dataset.inputIndex;
            var listener = Number(row.cells[1].querySelector("select").value);
            var length = Number(row.cells[3].querySelector("input").value);
            var offset = Number(row.cells[4].querySelector("input").value);

            if ((listener !== 1 && listener !== 2)
                || !Number.isInteger(length) || length < 1 || length > 65535
                || !Number.isInteger(offset) || offset < 0 || offset > 65535) {
                pc.toast.showError("Invalid input settings");
                this.refresh();
                return;
            }

            var inputSettings = {
                listener: listener,
                length: length,
                offset: offset
            };

            if (listener === 2) {
                var listenerId = Number(row.cells[2].querySelector("input").value);
                if (!Number.isInteger(listenerId) || listenerId < 0 || listenerId > 65535) {
                    pc.toast.showError("Invalid E1.31 universe");
                    this.refresh();
                    return;
                }
                inputSettings.listenerId = listenerId;
            }

            var inputs = {};
            inputs[inputIndex] = inputSettings;

            var self = this;
            $.ajax({
                url: pc.baseUrl + "/api/setting/input",
                type: "PUT",
                crossdomain: true,
                contentType: "application/json",
                data: JSON.stringify({ inputs: inputs }),
                success: function(){
                    pc.toast.showSuccess("Input settings saved");
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error saving input settings: " + errorThrown);
                    pc.toast.showError("Failed to save input settings");
                    self.refresh();
                }
            });
        },

        onShow: function(e){
            /// <summary>Event handler for when the panel is shown.</summary>
            
            // Set the active panel
            pc.panels.activePanel = pc.panels.inputPanel;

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
            this.raiseEvent("InputPanel.RefreshBegin");
        },
        
        onRefreshEnd: function() {
            // <summary>Raises the RefreshEnd even on the panel.</summary>

            // Hide the spinner
            this.spinner.hidden = true;

            // Raise the event
            this.raiseEvent("InputPanel.RefreshEnd");
        },

        onClearBegin: function() {
            // <summary>Raises the ClearBegin even on the panel.</summary>

            // Raise the event
            this.raiseEvent("InputPanel.ClearBegin");
        },

        clear: function(){
            /// <summary>Clear the data from the panel.</summary>

            // Raise the event
            this.onClearBegin();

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
            this.raiseEvent("InputPanel.ClearEnd");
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