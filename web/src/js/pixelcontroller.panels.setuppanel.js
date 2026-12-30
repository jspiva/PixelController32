/*-------------------------------------------------------------------------
pixelcontroller.panels.setuppanel.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.SetupPanel = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            spinner: "pc-panel-setup-spinner",
            saveButton: "pc-panel-setup-save",
            wifiSsid: "pc-panel-setup-wifi-ssid",
            wifiPassword: "pc-panel-setup-wifi-password",
            ethernetDhcp: "pc-panel-setup-ethernet-dhcp",
            ethernetIp: "pc-panel-setup-ethernet-ip",
            ethernetGateway: "pc-panel-setup-ethernet-gateway",
            ethernetSubnet: "pc-panel-setup-ethernet-subnet",
            ethernetDns: "pc-panel-setup-ethernet-dns"
        }

        /// <field name="spinner" type="Object">The spinner object for this class.</field>
        this.spinner = {}

        // Initialize this class
        this.init();
    };

    pc.SetupPanel.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Locate the spinner
            this.spinner = document.getElementById(this.elementIds.spinner);

            // Set event handlers
            $(this.element).on("show.bs.collapse", function(e) {
                pc.panels.setupPanel.onShow(e)
            });
            $(this.element).on("hide.bs.collapse", function(e){
                pc.panels.setupPanel.onHide(e)
            });

            var saveButton = document.getElementById(this.elementIds.saveButton);
            if (saveButton) {
                saveButton.addEventListener("click", function() {
                    pc.panels.setupPanel.save();
                });
            }
        },

        refresh: function(){
            /// <summary>Refresh the network data for the setup panel.</summary>

            this.onRefreshBegin();

            var self = this;

            $.when(
                $.ajax({
                    url: pc.baseUrl + "/api/setting/wifi",
                    type: "GET",
                    crossdomain: true,
                    dataType: "json",
                    accepts: "application/json"
                }),
                $.ajax({
                    url: pc.baseUrl + "/api/setting/ethernet",
                    type: "GET",
                    crossdomain: true,
                    dataType: "json",
                    accepts: "application/json"
                })
            ).done(function(wifiData, ethernetData){
                var wifiResponse = wifiData && wifiData[0] ? wifiData[0] : wifiData || {};
                var ethernetResponse = ethernetData && ethernetData[0] ? ethernetData[0] : ethernetData || {};
                self.refreshData(wifiResponse, ethernetResponse);
            }).fail(function(jqXHR, textStatus, errorThrown){
                console.log("Error loading setup data: " + errorThrown);
            }).always(function(){
                self.onRefreshEnd();
            });
        },

        refreshData: function(wifiData, ethernetData){
            /// <summary>Populate the setup fields with the latest configuration data.</summary>

            var wifiConfig = wifiData || {};
            var ethernetConfig = ethernetData || {};

            document.getElementById(this.elementIds.wifiSsid).value = wifiConfig.ssid || "";
            document.getElementById(this.elementIds.wifiPassword).value = "";

            document.getElementById(this.elementIds.ethernetDhcp).checked = (ethernetConfig.dhcp === 1 || ethernetConfig.dhcp === true);
            document.getElementById(this.elementIds.ethernetIp).value = ethernetConfig.ip || "";
            document.getElementById(this.elementIds.ethernetGateway).value = ethernetConfig.gateway || "";
            document.getElementById(this.elementIds.ethernetSubnet).value = ethernetConfig.subnet || "";
            document.getElementById(this.elementIds.ethernetDns).value = ethernetConfig.dns || "";
        },

        save: function(){
            /// <summary>Save the network settings for WiFi and Ethernet.</summary>

            var wifiPayload = {};
            var wifiSsid = document.getElementById(this.elementIds.wifiSsid).value;
            var wifiPassword = document.getElementById(this.elementIds.wifiPassword).value;

            if (wifiSsid) {
                wifiPayload.ssid = wifiSsid;
            }

            if (wifiPassword) {
                wifiPayload.password = wifiPassword;
            }

            var ethernetPayload = {
                dhcp: document.getElementById(this.elementIds.ethernetDhcp).checked ? 1 : 0,
                ip: document.getElementById(this.elementIds.ethernetIp).value,
                gateway: document.getElementById(this.elementIds.ethernetGateway).value,
                subnet: document.getElementById(this.elementIds.ethernetSubnet).value,
                dns: document.getElementById(this.elementIds.ethernetDns).value
            };

            this.onRefreshBegin();

            var self = this;

            $.ajax({
                url: pc.baseUrl + "/api/setting/wifi",
                type: "PUT",
                crossdomain: true,
                contentType: "application/json",
                data: JSON.stringify(wifiPayload),
                success: function(){
                    $.ajax({
                        url: pc.baseUrl + "/api/setting/ethernet",
                        type: "PUT",
                        crossdomain: true,
                        contentType: "application/json",
                        data: JSON.stringify(ethernetPayload),
                        success: function(){
                            self.refresh();
                        },
                        error: function(jqXHR, textStatus, errorThrown){
                            console.log("Error saving Ethernet settings: " + errorThrown);
                        },
                        complete: function(){
                            self.onRefreshEnd();
                        }
                    });
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error saving WiFi settings: " + errorThrown);
                    self.onRefreshEnd();
                }
            });
        },

        onShow: function(e){
            /// <summary>Event handler for when the panel is shown.</summary>

            // Set the active panel
            pc.panels.activePanel = pc.panels.setupPanel;

            // Refresh the network settings on display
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
            this.raiseEvent("SetupPanel.RefreshBegin");
        },
        
        onRefreshEnd: function() {
            // <summary>Raises the RefreshEnd even on the panel.</summary>

            // Hide the spinner
            this.spinner.hidden = true;

            // Raise the event
            this.raiseEvent("SetupPanel.RefreshEnd");
        },

        onClearBegin: function() {
            // <summary>Raises the ClearBegin even on the panel.</summary>

            // Raise the event
            this.raiseEvent("SetupPanel.ClearBegin");
        },

        onClearEnd: function() {
            // <summary>Raises the ClearEnd even on the panel.</summary>

            // Raise the event
            this.raiseEvent("SetupPanel.ClearEnd");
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