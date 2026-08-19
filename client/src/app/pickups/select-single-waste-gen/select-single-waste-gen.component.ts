import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { DropDownListComponent } from '@progress/kendo-angular-dropdowns';

// Services
import { PortalogicService, AuthService, SocketService } from "../../portalogic.service";

// Interfaces
import { Config } from "../../interfaces/config";
import { Events } from "../../enum/Events";
import { Fault } from "../../interfaces/websocket/fault";
import { WasteGeneratorIntf } from "../../interfaces/WasteGeneratorIntf";
import { StationTypes } from "../../enum/StationTypes";
import { ManifestPickupIntf } from "../../interfaces/ManifestPickupIntf";

// icons
import {
  faArrowUp,
  faArrowDown,
} from '@fortawesome/free-solid-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../../environments/environment";

@Component({
  selector: 'app-select-single-waste-gen',
  templateUrl: './select-single-waste-gen.component.html',
  styleUrls: ['./select-single-waste-gen.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class SelectSingleWasteGenComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "SelectSingleWasteGenComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  listener: keypress.Listener = new keypress.Listener();
  @ViewChild("selectWasteGenChild", { static: false }) public selectWasteGenChild!: DropDownListComponent;
  public spanishSelected: boolean = false;
  public stationID: number = 0;
  // waste generator
  wgnumber: number = 0;
  public selectedWasteGen: WasteGeneratorIntf;
  selectWasteGenData: Array<WasteGeneratorIntf> = [];
  selectWasteGenDefaultItem: any = { wgname: "Select type...", wgnumber: 0 };
  // subscriptions
  stationFault$: Subscription;
  // icons
  faArrowUp = faArrowUp;
  faArrowDown = faArrowDown;

  constructor(
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private notificationService: NotificationService,
    private socketService: SocketService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
    private location: Location,
  ) {
    // log
    this.logger.info(`${this.logID}constructor >> started`);

    // listen for keys (Note: must run in constructor to capture fast key presses)
    this.listener.register_many([
      { // F1 key (Start)
        "keys": "f1",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          this.authService.logout(true, true);
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F3 key pressed`);

          if (this.selectWasteGenData.length) {
            this.selectWasteGenChild.writeValue(this.selectWasteGenData[0]);
          }
        },
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F4 key pressed`);

          // validate
          if (!this.selectWasteGenData.length) {
            this.logger.warn(`${this.logID}selectWasteGenData has no length`);
            return;
          }

          // get values
          const selectedWasteGen = this.selectWasteGenChild.value;
          let selectWasteGenIndex = this.selectWasteGenData.findIndex(obj => obj.wgnumber == selectedWasteGen.wgnumber);
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> selectedWasteGen = ${JSON.stringify(selectedWasteGen)}; selectWasteGenIndex = ${selectWasteGenIndex}`);
          }

          // select next entry
          if (selectWasteGenIndex != (this.selectWasteGenData.length - 1)) {
            selectWasteGenIndex++;
            this.selectWasteGenChild.writeValue(this.selectWasteGenData[selectWasteGenIndex]);
            this.selectedWasteGen = this.selectWasteGenData[selectWasteGenIndex];
          }
        },
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F5 key pressed`);

          // validate
          if (!this.selectWasteGenData.length) {
            this.logger.warn(`${this.logID}selectWasteGenData has no length`);
            return;
          }

          // get values
          const selectedWasteGen = this.selectWasteGenChild.value;
          let selectWasteGenIndex = this.selectWasteGenData.findIndex(obj => obj.wgnumber == selectedWasteGen.wgnumber);
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> selectedWasteGen = ${JSON.stringify(selectedWasteGen)}; selectWasteGenIndex = ${selectWasteGenIndex}`);
          }

          // select previous entry
          if (selectWasteGenIndex) {
            selectWasteGenIndex--;
            this.selectWasteGenChild.writeValue(this.selectWasteGenData[selectWasteGenIndex]);
            this.selectedWasteGen = this.selectWasteGenData[selectWasteGenIndex];
          }
        },
      }, { // enter key
        "keys": "enter",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": async () => {
          this.logger.info(`${this.logID}constructor >> enter key pressed`);

          const selectedWasteGen: WasteGeneratorIntf = this.selectWasteGenChild.value;

          this.submit(selectedWasteGen);
        },
      }
    ]);

    // set data
    this.spanishSelected = this.authService.spanishSelected;
    this.authService.user.manifestPickups = [];
    this.selectedWasteGen = {
      "wgnumber": 0,
      "wgname": "",
      "ProductType": 0,
      "Address": "",
      "City": "",
      "State": "",
      "Zip": "",
      "PhoneNumber": "",
      "ActiveInd": 0,
      "SourceType": 0,
      "SubType": 0,
      "userdef1": "",
      "userdef2": "",
      "Notes": ""
    };

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        this.router.navigate(["fault", event.fault]);
      }
    });
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // get waste generators
      if (this.config?.designerTesting) {
        this.selectWasteGenData = [{
          "wgnumber": 10,
          "wgname": "McDonalds",
          "ProductType": 1,
          "Address": "1505 Butterfield Rd",
          "City": "Aurora",
          "State": "IL",
          "Zip": "60504",
          "PhoneNumber": "+16308510663",
          "ActiveInd": 1,
          "SourceType": 1,
          "SubType": 1,
          "userdef1": "spare 1",
          "userdef2": "spare 2",
          "Notes": ""
        }, {
          "wgnumber": 11,
          "wgname": "Burger King",
          "ProductType": 2,
          "Address": "1775 N Farnsworth Ave",
          "City": "Aurora",
          "State": "IL",
          "Zip": "60505",
          "PhoneNumber": "+13314314015",
          "ActiveInd": 1,
          "SourceType": 1,
          "SubType": 1,
          "userdef1": "spare 1",
          "userdef2": "spare 2",
          "Notes": ""
        }, {
          "wgnumber": 12,
          "wgname": "White Castle",
          "ProductType": 3,
          "Address": "1219 N Lake St",
          "City": "Aurora",
          "State": "IL",
          "Zip": "60506",
          "PhoneNumber": "+16308590130",
          "ActiveInd": 1,
          "SourceType": 1,
          "SubType": 1,
          "userdef1": "spare 1",
          "userdef2": "spare 2",
          "Notes": ""
        }];

        if (this.config?.keypadUsed) {
          setTimeout(() => {
            this.selectWasteGenChild.writeValue(this.selectWasteGenData[0]);
          }, 500);
        }

        this.selectedWasteGen = this.selectWasteGenData[0];
      } else {
        this.selectWasteGenData = await this.portalogicService.getWgnByAllowedCustomers(this.authService.user.truckNumber);
        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> selectWasteGenData = ${JSON.stringify(this.selectWasteGenData)}`);
        }

        // set default item to first element
        if (this.config?.keypadUsed && this.selectWasteGenData.length) {
          setTimeout(() => {
            this.selectWasteGenChild.writeValue(this.selectWasteGenData[0]);
            this.selectedWasteGen = this.selectWasteGenData[0];

            // open/close first dropdown to get DOM to update
            this.selectWasteGenChild.toggle();
            this.selectWasteGenChild.toggle();
          }, 500)
        }
      }
    } catch (error: any) {
      this.logger.error(`${this.logID}ngOnInit >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        cssClass: this.config?.tenInchScreenUsed ? "notificationErrorTenInchScreen" : "notificationErrorFiveInchScreen",
        position: { horizontal: "center", vertical: "top" },
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 5000,  // milliseconds
        animation: {
          type: "slide",
          duration: 150, // milliseconds (notif)
        },
      });
    }
  }

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 111 });
  }

  // other

  public back() {
    this.location.back();
  }

  public async submit(selectedWasteGen: WasteGeneratorIntf) {
    try {
      // get data
      const wgnumber = selectedWasteGen.wgnumber;

      // validate data
      if (!wgnumber) {
        this.notificationService.show({
          content: "Please select a waste stream.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 2000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
        return;
      }
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> wgnumber = ${wgnumber}`);
      }

      // create manifest pickup
      const manifestPickup: ManifestPickupIntf = {
        "ManifestNumber": this.authService.user.manifestNumber,
        "TruckNumber": this.authService.user.truckNumber,
        "initials": "",
        "WasteGeneratorID": wgnumber,
        // DataValue
        "Volume": this.authService.user.truckCapacity,
        "Address": selectedWasteGen.Address,
        "PhoneNumber": selectedWasteGen.PhoneNumber,
        "City": selectedWasteGen.City,
        "State": selectedWasteGen.State,
        "Zip": selectedWasteGen.Zip,
        "WasteGeneratorName": selectedWasteGen.wgname,
        "ProductType": selectedWasteGen.ProductType,  // waste generator's default product type set in Portalogic
        "non_wgn": false,
      };

      // set data
      this.authService.user.manifestPickups.push(manifestPickup);

      // log data
      this.logger.info(`${this.logID}submit >> wgnumber selected >> selectedWasteGen = ${JSON.stringify(selectedWasteGen)}`);

      // navigate
      if (this.config?.confirmSingleWasteGenScreenUsed) {
        this.router.navigate(["confirm-single-waste-gen"]);
      } else {
        this.router.navigate(["dispensing"]);
      }
    } catch (error: any) {
      this.logger.error(`${this.logID}submit >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        cssClass: this.config?.tenInchScreenUsed ? "notificationErrorTenInchScreen" : "notificationErrorFiveInchScreen",
        position: { horizontal: "center", vertical: "top" },
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 5000,  // milliseconds
        animation: {
          type: "slide",
          duration: 150, // milliseconds (notif)
        },
      });
    }
  }

  public logout() {
    this.authService.logout(true, true);
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
