import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router, ActivatedRoute } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { NumericTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { SocketService, PortalogicService, AuthService } from "../../portalogic.service";

// Interfaces
import { Config } from "../../interfaces/config";
import { Events } from "../../enum/Events";
import { Fault } from "../../interfaces/websocket/fault";
import { WasteGeneratorIntf } from "../../interfaces/WasteGeneratorIntf";
import { ManifestPickupIntf } from "../../interfaces/ManifestPickupIntf";

// icons
import {
  faArrowLeft,
  faCheck,
  faSignOut,
} from '@fortawesome/pro-regular-svg-icons';

// keyboard
import Keyboard from "simple-keyboard";

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../../environments/environment";
import * as Chance from 'chance';

@Component({
  selector: 'app-enter-wg-volume',
  templateUrl: './enter-wg-volume.component.html',
  styleUrls: ['./enter-wg-volume.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterWgVolumeComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterWgVolumeComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  enterWgVolume: number = 0;
  @ViewChild("enterWgVolumeChild", { static: false }) public enterWgVolumeChild!: NumericTextBoxComponent;
  wgn: number = 0;
  // keyboard
  keyboard: Keyboard | undefined = undefined;;
  keyboardNumberLayout: any = {
    "default": [
      "1 2 3",
      "4 5 6",
      "7 8 9",
      "0 {bksp}",
    ]
  };
  kbShiftToggle: string = "";
  kbCapsLockOn: boolean = false;
  kbValue: number = 0;
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  // subscriptions
  listener: keypress.Listener = new keypress.Listener();
  stationFault$: Subscription;

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private route: ActivatedRoute,
    private notificationService: NotificationService,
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

          this.enterWgVolumeChild.writeValue(0);
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // enter key
        "keys": "enter",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> enter key pressed`);

          this.submit();
        },
      }
    ]);

    // get data
    this.wgn = Number(this.route.snapshot.params.wgn) || 0;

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

      // testing login
      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
        this.wgn = 1;
        this.authService.user.manifestPickups.push({
          "ManifestNumber": Chance.default().guid(),
          "TruckNumber": Chance.default().integer({
            min: 1,
            max: 20
          }),
          "initials": "",
          "WasteGeneratorID": 1,
          // DataValue
          "Volume": Chance.default().integer({
            min: 1,
            max: 10000
          }),
          "Address": Chance.default().address(),
          "City": Chance.default().city(),
          "State": this.config?.DefaultState,
          "Zip": Chance.default().zip(),
          "PhoneNumber": Chance.default().phone(),
          "WasteGeneratorName": Chance.default().company(),
          "ProductType": 1,
          "non_wgn": false,
        })
      }

      // find pickup
      const pickup: ManifestPickupIntf | undefined = this.authService.user.manifestPickups.find(element => element.WasteGeneratorID === this.wgn);
      if (this.debug) {
        this.logger.debug(`${this.logID}ngOnInit >> pickup = ${JSON.stringify(pickup)}`);
      }

      // check if pickup was found
      if (!pickup) {
        throw new Error(`pickup not found in manifest >> wgn = ${this.wgn}`);
      }

      // set data
      this.kbValue = pickup.Volume;

      // setup input
      if (this.config?.keypadUsed) {
        // focus on input
        setTimeout(() => {
          this.enterWgVolumeChild.writeValue(pickup.Volume);
          this.enterWgVolumeChild.focus();
        }, 500);
      } else {
        setTimeout(() => {
          this.keyboard = new Keyboard({
            layout: this.keyboardNumberLayout,
            onChange: (input: string) => this.onChange(input),
            onKeyPress: (button: string) => this.onKeyPress(button),
            maxLength: 5,
            disableButtonHold: true,
          });

          // set value
          if (this.kbValue) {
            this.keyboard.setInput(this.kbValue.toString());
          }
        });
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 127 });
  }

  // keyboard

  private onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.kbValue = Number(input);
  }

  private onKeyPress(button: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onKeyPress >> button pressed >> button = ${button}`);
    }

    // handle shift, caps lock, and shift reset
    if (button === "{shift}") {
      this.handleShift();
    } else if (button === "{lock}") {
      this.kbCapsLockOn = !this.kbCapsLockOn; // toggle caps lock
      this.handleShift();
    } else if (!this.kbCapsLockOn) {  // turn off shift layout if the caps lock is not on
      if (this.kbShiftToggle === "shift") {
        this.handleShift();
      }
    }
  }

  private handleShift() {
    if (this.keyboard) {
      let currentLayout = this.keyboard.options.layoutName;
      this.kbShiftToggle = currentLayout === "default" ? "shift" : "default";

      this.keyboard.setOptions({
        layoutName: this.kbShiftToggle
      });
    }
  }

  // other

  public back() {
    this.location.back();
  }

  public submit() {
    // get data
    const enterWgVolume = this.enterWgVolumeChild.value;

    // validate
    if (!enterWgVolume) {
      this.notificationService.show({
        content: "Please enter a volume.",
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

    // find index of pickup in manifest
    const idx: number = this.authService.user.manifestPickups.findIndex(element => element.WasteGeneratorID === this.wgn);

    // update pickup
    this.authService.user.manifestPickups[idx].Volume = enterWgVolume;

    // get total volume of manifest
    let totalManifestVolume: number = 0;
    for (const manifestPickup of this.authService.user.manifestPickups) {
      totalManifestVolume += manifestPickup.Volume;
    }
    if (this.debug) {
      this.logger.debug(`${this.logID}submit >> enterWgVolume = ${enterWgVolume}; totalManifestVolume = ${totalManifestVolume}`);
    }

    // validate
    if (this.authService.user.debitAccount) {
      if (this.config?.trucksUsed) {
        if (totalManifestVolume > this.authService.user.capacityBalance) {
          this.notificationService.show({
            content: "Your capacity balance is too low.",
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
      } else {
        if (totalManifestVolume > this.authService.user.accountBalance) {
          this.notificationService.show({
            content: "Your account balance is too low.",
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
      }
    }

    // log data
    this.logger.info(`${this.logID}submit >> volume selected >> enterWgVolume = ${enterWgVolume}`);

    // navigate
    this.router.navigate(["confirm-pickups"]);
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
