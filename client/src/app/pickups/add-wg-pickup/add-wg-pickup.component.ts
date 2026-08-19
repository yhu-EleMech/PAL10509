import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router, ActivatedRoute } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { AutoCompleteComponent } from '@progress/kendo-angular-dropdowns';

// Services
import { PortalogicService, AuthService, SocketService } from "../../portalogic.service";

// Interfaces
import { Config } from "../../interfaces/config";
import { Events } from "../../enum/Events";
import { Fault } from "../../interfaces/websocket/fault";
import { WasteGeneratorIntf } from "../../interfaces/WasteGeneratorIntf";
import { ManifestPickupIntf } from "../../interfaces/ManifestPickupIntf";

// keyboard
import Keyboard from "simple-keyboard";

// icons
import { faExclamationTriangle, faSearch } from '@fortawesome/pro-regular-svg-icons';
import { faArrowUp, faArrowDown } from '@fortawesome/free-solid-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../../environments/environment";
import * as Chance from 'chance';

@Component({
  selector: 'app-add-wg-pickup',
  templateUrl: './add-wg-pickup.component.html',
  styleUrls: ['./add-wg-pickup.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class AddWgPickupComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "AddWgPickupComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  listener: keypress.Listener = new keypress.Listener();
  public editingValue: boolean = false;
  // autocomplete
  pickupValue: string = "";
  wgn: number = 0;
  @ViewChild("wasteGenChild", { static: false }) public wasteGenChild!: AutoCompleteComponent;
  public wasteGens: Array<WasteGeneratorIntf> = [];
  public wasteGensLoading: boolean = false;
  // icons
  faExclamationTriangle = faExclamationTriangle;
  faSearch = faSearch;
  faArrowUp = faArrowUp;
  faArrowDown = faArrowDown;
  // keyboard
  keyboard: Keyboard | undefined = undefined;;
  keyboardTextLayout: any = {
    "default": [
      "1 2 3 4 5 6 7 8 9 0 {bksp}",
      "Q W E R T Y U I O P",
      "A S D F G H J K L",
      "Z X C V B N M",
      "{space} {search}"
    ],
  };
  kbShiftToggle: string = "";
  kbCapsLockOn: boolean = false;
  // subscriptions
  stationFault$: Subscription;

  constructor(
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private route: ActivatedRoute,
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

          this.wasteGenChild.writeValue("");
          if (this.keyboard) {
            this.keyboard.setInput("");
          }

        },
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F4 key pressed`);

          // validate
          if (!this.wasteGens.length) {
            this.logger.warn(`${this.logID}constructor >> wasteGens has no length`);
            return;
          }

          // get values
          const wgname = this.wasteGenChild.value;
          let wasteGenIndex = this.wasteGens.findIndex(obj => obj.wgname == wgname);
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> wgname = ${wgname}; wasteGenIndex = ${wasteGenIndex}`);
          }

          // select next entry
          if (wasteGenIndex != (this.wasteGens.length - 1)) {
            wasteGenIndex++;
            this.wasteGenChild.writeValue(this.wasteGens[wasteGenIndex].wgname);
          }
        },
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F5 key pressed`);

          // validate
          if (!this.wasteGens.length) {
            this.logger.warn(`${this.logID}constructor >> wasteGens has no length`);
            return;
          }

          // get values
          const wgname = this.wasteGenChild.value;
          let wasteGenIndex = this.wasteGens.findIndex(obj => obj.wgname == wgname);
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> wgname = ${wgname}; wasteGenIndex = ${wasteGenIndex}`);
          }

          // select previous entry
          if (wasteGenIndex > 0) {
            wasteGenIndex--;
            this.wasteGenChild.writeValue(this.wasteGens[wasteGenIndex].wgname);
          }
        },
      }, { // enter key
        "keys": "enter",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": async () => {
          this.logger.info(`${this.logID}constructor >> enter key pressed`);

          this.submit();
        },
      }
    ]);

    // get data
    this.wgn = Number(this.route.snapshot.params.wgn) || 0;

    // set data
    if (this.wgn) {
      this.editingValue = true;
      this.logger.info(`${this.logID}constructor >> editing pickup >> wgn = ${this.wgn}`);
    }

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

      // get waste generators
      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();

        for (let index = 0; index < 100; index++) {
          this.wasteGens.push({
            "wgnumber": Chance.default().integer({
              min: 1,
              max: 1000
            }),
            "wgname": Chance.default().company(),
            "ProductType": Chance.default().integer({
              min: 1,
              max: 20
            }),
            "Address": Chance.default().address(),
            "City": Chance.default().city(),
            "State": this.config?.DefaultState,
            "Zip": Chance.default().zip(),
            "PhoneNumber": Chance.default().phone(),
            "ActiveInd": 1,
            "SourceType": 1,
            "SubType": 1,
            "userdef1": "",
            "userdef2": "",
            "Notes": ""
          });
        }

        // sort list by name
        this.wasteGens.sort((a, b) => a.wgname.toLowerCase().localeCompare(b.wgname.toLowerCase()));
      } else {
        this.wasteGensLoading = true;

        if (this.config?.allowedCustomersWgUsed) {
          // get data
          this.wasteGens = await this.portalogicService.getWgnByAllowedCustomers(this.authService.user.truckNumber);
        } else {
          // get URL
          const url: string = "get_wgn";

          // get data
          this.wasteGens = await this.portalogicService.getWGN();
        }
        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> wasteGens = ${JSON.stringify(this.wasteGens)}`);
        }

        // select entry to edit
        if (this.editingValue) {
          // find waste generator
          const wasteGen: WasteGeneratorIntf | undefined = this.wasteGens.find(element => element.wgnumber === this.wgn);

          // check if waste generator was found
          if (!wasteGen) {
            throw new Error(`waste generator not found >> wgn = ${this.wgn}`);
          }

          // set data (with delay to allow components to initialize)
          setTimeout(() => {
            this.wasteGenChild.writeValue(wasteGen.wgname);
            if (this.keyboard) {
              this.keyboard.setInput(wasteGen.wgname);
            }
          });
        }

        this.wasteGensLoading = false;
      }

      // create keyboard
      if (this.config?.tenInchScreenUsed) {
        setTimeout(() => {
          // create keyboard
          this.keyboard = new Keyboard({
            useButtonTag: true,
            layout: this.keyboardTextLayout,
            onChange: (input: string) => this.onChange(input),
            onKeyPress: (button: string) => this.onKeyPress(button),
            maxLength: 25,
            disableButtonHold: true,
            display: {
              "{bksp}": "backspace",
              "{space}": "space",
              "{search}": "search",
            },
          });
        });
      }
    } catch (error: any) {
      this.wasteGensLoading = false;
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 107 });
  }

  // keyboard

  private onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.pickupValue = input;
    this.wasteGenChild.writeValue(input);
  }

  private onKeyPress(button: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onKeyPress >> button pressed >> button = ${button}`);
    }

    // handle shift, caps lock, and shift reset
    if (button === "{search}") {
      this.wasteGenChild.searchBarChange(this.pickupValue);
    }
  }

  // other

  public back() {
    this.location.back();
  }

  public async submit() {
    try {
      // get data
      const wgname: string = this.wasteGenChild.value;

      // validate data
      if (!wgname) {
        this.notificationService.show({
          content: "Please select a waste generator.",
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
        this.logger.debug(`${this.logID}submit >> wgname = ${wgname}`);
      }

      // find waste generator
      const wasteGen: WasteGeneratorIntf | undefined = this.wasteGens.find(element => element.wgname === wgname);

      // check if waste generator was found
      if (!wasteGen) {
        this.logger.warn(`${this.logID}submit >> waste generator not found`);
        this.notificationService.show({
          content: "Select a waste generator from the list.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
        return;
      }

      // create manifest pickup
      const manifestPickup: ManifestPickupIntf = {
        "ManifestNumber": this.authService.user.manifestNumber,
        "TruckNumber": this.authService.user.truckNumber,
        "initials": "",
        "WasteGeneratorID": wasteGen.wgnumber,
        // DataValue
        "Volume": 0,
        "Address": wasteGen.Address,
        "PhoneNumber": wasteGen.PhoneNumber,
        "City": wasteGen.City,
        "State": wasteGen.State,
        "Zip": wasteGen.Zip,
        "WasteGeneratorName": wasteGen.wgname,
        "ProductType": wasteGen.ProductType,  // waste generator's default product type set in Portalogic
        "non_wgn": false,
      };

      // create or update pickup
      if (this.editingValue) {
        // find index of editing waste generator
        const idx: number = this.authService.user.manifestPickups.findIndex(element => element.WasteGeneratorID === this.wgn);

        // update existing entry
        this.authService.user.manifestPickups[idx] = manifestPickup;
      } else {
        // push new pickup
        this.authService.user.manifestPickups.push(manifestPickup);
      }

      // log data
      this.logger.info(`${this.logID}submit >> wasteGen selected >> wasteGen = ${JSON.stringify(wasteGen)}`);

      // navigate
      if (this.config?.wgPickupVolumeUsed) {
        this.router.navigate(["enter-wg-volume", wasteGen.wgnumber]);
      } else {
        this.logger.error(`${this.logID}submit >> case unhandled`);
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
    if (this.keyboard) {
      this.keyboard.destroy();
    }
    this.stationFault$.unsubscribe();
  }

}
