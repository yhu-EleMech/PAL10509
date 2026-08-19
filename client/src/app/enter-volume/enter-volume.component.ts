import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { NumericTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { StationTypes } from "../enum/StationTypes";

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
import { environment } from "../../environments/environment";
import { TransStartedIntf } from '../interfaces/websocket/TransStartedIntf';

@Component({
  selector: 'app-enter-volume',
  templateUrl: './enter-volume.component.html',
  styleUrls: ['./enter-volume.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterVolumeComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterVolumeComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  public fillStation: boolean = false;
  public dumpStation: boolean = false;
  private isInputFocused: boolean = false;
  requestedVolume: number = 0;
  @ViewChild("requestedVolumeChild", { static: false }) public requestedVolumeChild!: NumericTextBoxComponent;
  public focusIntv: NodeJS.Timer | undefined = undefined;
  public spanishSelected: boolean = false;
  public editingValue: boolean = false;
  public showBackButton: boolean = false;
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
  keyboardNumberLayoutSmall: any = {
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

          this.requestedVolumeChild.writeValue(0);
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

    // set data
    this.spanishSelected = this.authService.spanishSelected;
    // this.spanishSelected = true;  // testing
    this.editingValue = this.authService.editingValue;
    this.kbValue = this.authService.user.requestedVolume;
    this.showBackButton = this.authService.user.debitAccount;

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

      if (this.config?.StationType == StationTypes.WATER) {
        this.fillStation = true;
      } else if (this.config?.StationType == StationTypes.DUMP) {
        this.dumpStation = true;
      } else {
        this.logger.error(`${this.logID}ngOnInit >> case unhandled`);
      }

      // testing login
      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // focus on input
      if (this.config?.keypadUsed) {
        setTimeout(() => {
          this.requestedVolumeChild.focus();
        }, 500);
      } else {
        setTimeout(() => {
          this.keyboard = new Keyboard({
            layout: this.config?.fiveInchScreenUsed ? this.keyboardNumberLayoutSmall : this.keyboardNumberLayout,
            onChange: (input: string) => this.onChange(input),
            onKeyPress: (button: string) => this.onKeyPress(button),
            maxLength: 4,
            disableButtonHold: true,
            display: {
              "{bksp}": `<img src="assets/material-symbols--backspace-outline.svg" alt="backspace" class="bksp">`,
            },
            theme: "hg-theme-default hg-layout-default myTheme",
            buttonTheme: [
              {
                class: "hg-red no-cursor",
                buttons: "0 1 2 3 4 5 6 7 8 9 {bksp}"
              },
            ]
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

  onFocus(): void {
    this.isInputFocused = true;
  }
  
  onBlur(): void {
    this.isInputFocused = false;
  }

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 119 });
  }

  ngAfterViewChecked() {
    if (this.requestedVolumeChild && !this.isInputFocused) {
      this.requestedVolumeChild.focus();
    }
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
    // get
    const requestedVolume = this.requestedVolumeChild.value;
    if (this.debug) {
      this.logger.debug(`${this.logID}submit >> requestedVolume = ${requestedVolume}`);
    }

    // validate
    if (!requestedVolume) {
      this.notificationService.show({
        content: "Please enter a volume.",
        cssClass: `hiddenNotification ${
          this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
        }`,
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
    if (this.authService.user.debitAccount) {
      if (this.config?.trucksUsed) {
        if (requestedVolume > this.authService.user.capacityBalance) {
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
        if (requestedVolume > this.authService.user.accountBalance) {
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

    // get data
    let fillPointNum = this.authService.user.fillPointNum;

    // set data
    this.authService.user.requestedVolume = requestedVolume;
    let data: TransStartedIntf = {
      "product_type": this.authService.user.productTypeID,
      "product_type_sub_type": this.authService.user.subProductTypeID,
      "requested_volume": this.authService.user.requestedVolume,
      "manifest_number": this.authService.user.manifestNumber,
      "spare1": this.authService.user.spare1,
      "spare2": this.authService.user.spare2,
      "spare3": this.authService.user.spare3,
      "spare4": this.authService.user.spare4,
      "spare5": this.authService.user.spare5,
      "spare9": this.authService.user.spare9,
      "spare12": this.authService.user.spare12,
      "spare13": this.authService.user.spare13,
      "spare14": this.authService.user.spare14,
    };
    switch (fillPointNum) {
      case 1: {
        this.authService.fillPointOneEnterVolume = requestedVolume;
        if (this.authService.user.accessNumber == "999999") {
          this.socketService.sendEvent(Events.TRANS_1_SET, data);
        }
        break;
      }
      case 2: {
        this.authService.fillPointTwoEnterVolume = requestedVolume;
        if (this.authService.user.accessNumber == "999999") {
          this.socketService.sendEvent(Events.TRANS_1_SET, data);
        }
        break;
      }
      default: {
        this.logger.error(`${this.logID}submit >> fillPointNum unhandled >> fillPointNum = ${fillPointNum}`);
        break;
      }
    }

    // log data
    this.logger.info(`${this.logID}submit >> requested volume selected >> requested volume = ${requestedVolume}; fillPointNum = ${fillPointNum}`);

    // navigate
    if (this.editingValue && this.config?.confirmScreenUsed) {
      this.router.navigate(["confirm"]);
    } else if (this.config?.enterSpare12ScreenUsed) {
      this.router.navigate(["enter-spare12"]);
    } else if (this.authService.user.accessNumber == "999999") {
      this.router.navigate(["confirm-dispensing"]);
    } else if (this.config?.confirmScreenUsed) {
      this.router.navigate(["confirm"]);
    } else {
      this.router.navigate(["dispensing"]);
    }
  }

  public logout() {
    this.authService.logout(true, true);
  }

  public requestedVolumeFocus() {
    if (this.focusIntv) {
      clearInterval(this.focusIntv);
    }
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
