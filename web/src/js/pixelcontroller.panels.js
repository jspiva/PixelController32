/*-------------------------------------------------------------------------
pixelcontroller.panels.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.Panels = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            inputPanel: "pc-panel-input",
            outputPanel: "pc-panel-output",
            statusPanel: "pc-panel-status",
            setupPanel: "pc-panel-setup",
            testPanel: "pc-panel-test"
        }

        /// <field name="statusPanel" type="Object">The current active panel.</field>
        this.activePanel = {};

        /// <field name="statusPanel" type="Object">The status panel object.</field>
        this.statusPanel = {};

        /// <field name="setupPanel" type="Object">The setup panel object.</field>
        this.setupPanel = {};

        /// <field name="inputPanel" type="Object">The input panel object.</field>
        this.inputPanel = {};

        /// <field name="outputPanel" type="Object">The output panel object.</field>
        this.outputPanel = {};

        // <field name="testtPanel" type="Object">The test panel object.</field>
        this.testPanel = {};
    };

    pc.Panels.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Create the panels
            this.statusPanel = new pc.StatusPanel(this.elementIds.statusPanel);
            this.setupPanel = new pc.SetupPanel(this.elementIds.setupPanel);
            this.inputPanel = new pc.InputPanel(this.elementIds.inputPanel);
            this.outputPanel = new pc.OutputPanel(this.elementIds.outputPanel);
            this.testPanel = new pc.TestPanel(this.elementIds.testPanel);

            // Set the default panel
            this.activePanel = this.statusPanel;

            // Initialize the collapse
            $(this.element).collapse();
        }

    };

}(window.pc = window.pc || {} , jQuery));