/*-------------------------------------------------------------------------
pixelcontroller.panels.js for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
"use strict";

(function(pc,$,undefined) {
    
    pc.NavBar = function (elementId) {

        /// <field name="element" type="Object">The DOM root element id of this class.</field>
        this.elementId = elementId;

        /// <field name="element" type="Object">The DOM element of this class.</field>
        this.element = document.getElementById(this.elementId);

        /// <field name="elementIds" type="Object">The child DOM element of this class.</field>
        this.elementIds = {
            items:{
                status:"pc-navbar-item-status",
                setup:"pc-navbar-item-setup",
                input:"pc-navbar-item-input",
                output:"pc-navbar-item-output",
                test:"pc-navbar-item-test"
            }
        }

        this.primaryColors = {
            status:'255, 0, 0', // Red
            setup:'0, 192, 0', // Green
            input:'0, 0, 255', // Blue
            output:'255, 144, 16', // Orange
            test:'192, 0, 192' // Purple
        }

        this.primaryLightColors = {
            status:'255, 32, 32', // Red
            setup:'32, 192, 32', // Green
            input:'32, 32, 255', // Blue
            output:'255, 160, 32', // Orange
            test:'192, 32, 192' // Purple
        }

        this.primaryLighterColors = {
            status:'255, 64, 64', // Red
            setup:'64, 192, 64', // Green
            input:'64, 64, 255', // Blue
            output:'255, 192, 64', // Orange
            test:'192, 64, 192' // Purple
        }

        this.primaryLightestColors = {
            status:'255, 128, 128', // Red
            setup:'128, 192, 128', // Green
            input:'128, 128, 255', // Blue
            output:'255, 255, 128', // Orange
            test:'192, 128, 192' // Purple
        }
    };

    pc.NavBar.prototype = {
        init: function(){
            /// <summary>Initialize the class</summary>

            // Render anything that needs to be rendered
            this.render(); 

            // Loop through the item elements
            for(const itemKey in this.elementIds.items){

                // Get the item
                var itemElement = document.getElementById(this.elementIds.items[itemKey])

                // Set event handlers
                itemElement.onclick = function (e) {pc.navbar.clickHandler(e);}
                itemElement.onmouseover = function (e) {pc.navbar.mouseoverHandler(e);}
                itemElement.onmouseout = function (e) {pc.navbar.mouseoutHandler(e);}
            }

            document.getElementById("pc-navbar-item-restart").addEventListener("click", function(){
                pc.navbar.restart();
            });

            // Click on the status item, it is the default
            var statusNavBarItem = document.getElementById(this.elementIds.items["status"]);
            statusNavBarItem.click();

        },

        render: function() {
            /// <summary>Render the Ui</summary>



           
        },

        mouseoverHandler: function(e){
            /// <summary>Process a nav item mouseover</summary>

            // Loop through the item elements, to find the changed value
            for(var itemKey in pc.navbar.elementIds.items){

                if(pc.navbar.elementIds.items[itemKey] == e.target.id){
                    e.target.style.color = 'rgb(' + pc.navbar.primaryColors[itemKey] + ')';
                }
            }          
        },

        mouseoutHandler: function(e){
            /// <summary>Process a nav item mouseout</summary>

            // check if the item is collapsed or not, by checking the classes
            if(e.target.classList.contains('collapsed')){
                e.target.style.color = '';
            }
        },

        clickHandler: function(event){
            /// <summary>Process a nav item click</summary>

            // Loop through the item elements, to find the changed value
            for(var itemKey in pc.navbar.elementIds.items){

                if(pc.navbar.elementIds.items[itemKey] == event.target.id){

                    // Update the primary color
                    document.documentElement.style.setProperty('--bs-primary-rgb', pc.navbar.primaryColors[itemKey]);
                    document.documentElement.style.setProperty('--bs-primarylight-rgb', pc.navbar.primaryLightColors[itemKey]);
                    document.documentElement.style.setProperty('--bs-primarylighter-rgb', pc.navbar.primaryLighterColors[itemKey]);
                    document.documentElement.style.setProperty('--bs-primarylightest-rgb', pc.navbar.primaryLightestColors[itemKey]);

                    // Update the selected item
                    event.target.style.color = 'rgb(var(--bs-primary-rgb))';

                } else { 
                    document.getElementById(pc.navbar.elementIds.items[itemKey]).style.color = '';
                }
            }
        },

        restart: function(){
            $.ajax({
                url: pc.baseUrl + "/api/restart",
                type: "PUT",
                crossdomain: true,
                accepts: "application/json",
                success: function(){
                    pc.toast.showSuccess("Restart request accepted");
                },
                error: function(jqXHR, textStatus, errorThrown){
                    console.log("Error requesting device restart: " + errorThrown);
                    pc.toast.showError("Restart request failed");
                }
            });
        }
    };

}(window.pc = window.pc || {} , jQuery));