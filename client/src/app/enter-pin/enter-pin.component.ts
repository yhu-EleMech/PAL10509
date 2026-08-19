import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild, ChangeDetectorRef } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent } from '@progress/kendo-angular-inputs';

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
// import layout from "simple-keyboard-layouts/build/layouts/spanish";

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-enter-pin',
  templateUrl: './enter-pin.component.html',
  styleUrls: ['./enter-pin.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterPinComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterPinComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  PIN: string = "";
  PINMask: string = "0000";
  public cdRef!: ChangeDetectorRef;
  private isInputFocused: boolean = false;
  @ViewChild("PINchild", { static: false }) public PINchild: MaskedTextBoxComponent | undefined;
  listener: keypress.Listener = new keypress.Listener();
  loginAttempts: number = 0;
  maxLoginAttempts: number = 0;
  public spanishSelected: boolean = false;
  public focusIntv: NodeJS.Timer | undefined = undefined;
  public accessNumber: string | undefined = undefined;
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
  kbValue: string = "";
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  // subscriptions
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
      
          if (this.PINchild) {
            this.PINchild.writeValue(""); // Clear field
          }

          this.kbValue = "";
          this.checkAccessNumberValidity();
      
          // Force Angular to detect changes
          this.cdRef.detectChanges();
        },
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
      this.maxLoginAttempts = this.config?.maxLoginAttempts;

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // listen for keys
      if (this.config?.keypadUsed) {
        // focus on input; use interval in case it is not loaded yet
        this.focusIntv = setInterval(() => {
          if (this.PINchild) {
            this.PINchild.focus();
          }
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
        });
      }
      this.accessNumber = this.authService.user.accessNumber;
      console.log(this.accessNumber)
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 104 });
  }

  ngAfterViewChecked() {
    if (this.PINchild && !this.isInputFocused) {
      this.PINchild.focus();
    }
  }

  // Enable/disable submit button based on kbValue
  isSubmitDisabled: boolean = true; // Initially disabled

  checkAccessNumberValidity(): void {
    this.isSubmitDisabled = !this.kbValue || this.kbValue.trim().length === 0;
  }

  // keyboard

  private onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.kbValue = input;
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

  public async submit() {
    try {
      // get
      let PIN: number = 0;
      if (this.PINchild) {
        PIN = Number(this.PINchild.value);
      }
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> PIN = ${PIN}`);
      }

      // log data
      this.logger.info(`${this.logID}submit >> PIN entered >> PIN = ${PIN}`);

      // validate
      if (!PIN) {
        this.notificationService.show({
          content: "Please enter a PIN.",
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
      if (PIN != this.authService.user.accessPIN) {
        this.logger.warn(`${this.logID}submit >> incorrect PIN >> user entered PIN = ${PIN}; correct accessPIN = ${this.authService.user.accessPIN}`);

        // handle login attempts
        this.loginAttempts += 1;
        if (this.loginAttempts >= this.maxLoginAttempts) {
          this.authService.logout(true, true);
          this.notificationService.show({
            content: "Too many retries",
            cssClass: `hiddenNotification ${
              this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
            }`,
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 3000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });
        } else {
          // clear value
          if (this.PINchild) {
            this.PINchild.writeValue("");
          }
          if (!this.config?.keypadUsed) {
            if (this.keyboard) {
              this.keyboard.clearInput();
            }
          }

          // show popup
          this.notificationService.show({
            content: "Incorrect PIN.",
            cssClass: `hiddenNotification ${
              this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
            }`,
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 3000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });
        }

        // return
        return;
      }

      // handle scale
      let openScaleRecordsCount: number = 0;
      if (this.config?.StationType == StationTypes.SCALE) {
        // check for existing open scale records
        const checkOpenScaleRecordsResp = await this.portalogicService.checkOpenScaleRecords(this.authService.user.accessCodeID);
        openScaleRecordsCount = checkOpenScaleRecordsResp.count;

        // there should only every be 0 or 1 open scale records at a time for an access number at time of login
        if (openScaleRecordsCount > 1) {
          this.notificationService.show({
            content: `${openScaleRecordsCount} open scale records exist.Try again later.`,
            cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 5000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });

          // logout
          this.authService.logout(true, true);

          return;
        }
      } else if (this.config?.StationType == StationTypes.SCALE_DUMP) {
        // check for existing scale open records
        const checkOpenScaleRecordsResp = await this.portalogicService.checkScaleOpenRecords(this.authService.user.accessCodeID);
        openScaleRecordsCount = checkOpenScaleRecordsResp.count;

        if (!openScaleRecordsCount) {
          this.notificationService.show({
            content: "Scale record is missing.  Go to scale first.",
            cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 7000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });

          // logout
          this.authService.logout(true, true);

          return;
        } else if (openScaleRecordsCount > 1) {
          this.notificationService.show({
            content: `${openScaleRecordsCount} open scale records exist.Try again later.`,
            cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 5000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });

          // logout
          this.authService.logout(true, true);

          return;
        }
      }

      // set data
      this.authService.userLoggedIn = true;

      // emit event
      let data = {
        "access_number": this.authService.user.accessNumber,
        "truck_number": this.authService.user.truckNumber,
      }
      switch (this.authService.fillPointNum) {
        case 1: {
          this.socketService.sendEvent(Events.USER_1_LOGGED_IN, data);
          break;
        }
        case 2: {
          this.socketService.sendEvent(Events.USER_2_LOGGED_IN, data);
          break;
        }
        default: {
          this.logger.error(`${this.logID}submit >> fillPointNum unhandled >> fillPointNum = ${this.authService.fillPointNum}`);
          break;
        }
      }

      // log user
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> this.authService.user = ${JSON.stringify(this.authService.user)}`);
      }

      // navigate
      if (this.config?.selectSingleWasteGenScreenUsed) {
        this.router.navigate(["select-single-waste-gen"]);
      } else if (this.config?.enterWgPickupScreenUsed) {
        this.router.navigate(["add-wg-pickup"]);
      } else if (this.config?.StationType == StationTypes.SCALE) {
        if (openScaleRecordsCount == 1) {
          this.socketService.sendEvent(Events.GET_SCALE_WEIGHT);
          this.router.navigate(["please-wait", openScaleRecordsCount]);
        } else {
          if (this.config?.selectProductTypeScreenUsed) {
            this.router.navigate(["product-type"]);
          } else {
            this.logger.warn(`${this.logID}submit >> case unhandled`);
          }
        }
      } else if (this.config?.StationType == StationTypes.SCALE_DUMP) {
        if (this.config?.enterSpare9ScreenUsed) {
          this.router.navigate(["enter-spare9"]);
        } else {
          this.logger.warn(`${this.logID}submit >> case unhandled`);
        }
      } else if (this.config?.StationType == StationTypes.DUMP) {
        if (this.config?.enterManifestScreenUsed) {
          this.router.navigate(["enter-manifest"]);
        } else if (this.config?.selectProductTypeScreenUsed) {
          this.router.navigate(["product-type"]);
        } else {
          this.logger.warn(`${this.logID}submit >> case unhandled`);
        }
      } else if ((this.config?.StationType == StationTypes.WATER) && this.authService.user.debitAccount) {
        this.router.navigate(["account-volume"]);
      } else if (this.config?.enterSpare5ScreenUsed) {
        this.router.navigate(["enter-spare5"]);
      } else {
        this.router.navigate(["enter-volume"]);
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

  public PINfocus() {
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
