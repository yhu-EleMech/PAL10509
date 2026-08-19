import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild, ElementRef, ChangeDetectorRef } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { PortalogicService, AuthService, SocketService } from "../portalogic.service";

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

@Component({
  selector: 'app-enter-access-number',
  templateUrl: './enter-access-number.component.html',
  styleUrls: ['./enter-access-number.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterAccessNumberComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterAccessNumberComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  private accessNumberName: string = "Access Number";  // default `Access Number`
  public accessNumber: string = "";
  public accessNumberMask: string = "AAAAAAAAAA";
  public cdRef!: ChangeDetectorRef;
  PIN: string = "";
  PINMask: string = "0000";
  private isInputFocused: boolean = false;
  isPinReadonly: boolean = true; // gray out pin field
  message: string = "";
  loginAttempts: number = 0;
  maxLoginAttempts: number = 0;
  @ViewChild("accessNumberChild", { static: false }) public accessNumberChild: MaskedTextBoxComponent | undefined;
  public spanishSelected: boolean = false;
  public focusIntv: NodeJS.Timer | undefined = undefined;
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
  public kbValue: string = "";
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  // subscriptions
  listener: keypress.Listener = new keypress.Listener();
  stationFault$: Subscription;

  constructor(
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private socketService: SocketService,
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
      
          if (this.accessNumberChild) {
            this.accessNumberChild.writeValue(""); // Clear field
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
          if (this.debug) {
            this.logger.debug(`${this.logID}ngOnInit >> enter key pressed`);
          }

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

      // focus on input; use interval in case it is not loaded yet
      if (this.config?.keypadUsed) {
        this.focusIntv = setInterval(() => {
          if (this.accessNumberChild) {
            this.accessNumberChild.focus();
          }
        }, 500);
      } else {
        setTimeout(() => {
          this.keyboard = new Keyboard({
            layout: this.config?.fiveInchScreenUsed ? this.keyboardNumberLayoutSmall : this.keyboardNumberLayout,
            onChange: (input: string) => this.onChange(input),
            onKeyPress: (button: string) => this.onKeyPress(button),
            maxLength: 10,
            disableButtonHold: true,
            display: {
              "{bksp}": `<img src="assets/material-symbols--backspace-outline.svg" alt="backspace" class="bksp">`,
            },
            theme: "hg-theme-default hg-layout-default myTheme",
            buttonTheme: [
              {
                class: "hg-red no-cursor num-button-fb",
                buttons: "0 1 2 3 4 5 6 7 8 9 {bksp}"
              },
            ]
          });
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 123 });
  }
  
  ngAfterViewChecked() {
    if (this.accessNumberChild && !this.isInputFocused) {
      this.accessNumberChild.focus();
    }
  }

    // Update from kendo-maskedtextbox
  onMaskedTextboxInput(event: any): void {
    this.kbValue = event.target.value; // Synchronize kbValue
    this.syncAccessNumber();
  }

  // Update from simple-keyboard 
  onKeyboardInput(input: string): void {
    this.onChange(input); 
    this.syncAccessNumber();
  }

  // Sync kbValue with accessNumber
  private syncAccessNumber(): void {
    this.accessNumber = this.kbValue.trim(); 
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
      let accessNumber: string = "";
      if (this.accessNumberChild) {
        accessNumber = this.accessNumberChild.value;
      }

      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> accessNumber = ${accessNumber}`);
      }

      // validate
      if (!accessNumber) {
        this.notificationService.show({
          content: `Please enter an ${this.accessNumberName}.`,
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
        return;
      }

      // login
      if (!this.config?.designerTesting) {
        await this.authService.login(accessNumber);
      }

      // validate login
      let accountStatus: number = this.authService.user.accountStatus;
      if (!this.authService.user.accessCodeID) {
        this.logger.warn(`${this.logID}submit >> access number ${this.authService.user.accessCodeID} doest not exist in Portalogic`);
        accountStatus = 0;  // wrong access number
      } else if (this.config?.trucksUsed) {
        if (!this.authService.user.truckNumber) {
          this.logger.warn(`${this.logID}submit >> access number ${this.authService.user.accessCodeID} exists, but there is no truck assigned to it`);
          accountStatus = 5;  // truck missing
        } else if (!this.authService.user.truckActive) {
          this.logger.warn(`${this.logID}submit >> access number ${this.authService.user.accessCodeID} exists, but truck ${this.authService.user.truckNumber} is inactive`);
          accountStatus = 6;  // truck inactive
        }
      }

      // handle data
      switch (accountStatus) {
        case -1: // wrong activation code
          {
            this.logger.warn(`${this.logID}submit >> access number does not exist`);
            this.notificationService.show({
              content: `${this.accessNumberName} does not exist.`,
              cssClass: `hiddenNotification ${
                this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
              }`,
              position: { horizontal: "center", vertical: "top" },
              type: { style: "warning", icon: false },  // none, success, error, warning, info
              hideAfter: 4000,  // milliseconds
              animation: {
                type: "slide",
                duration: 150, // milliseconds (notif)
              },
            });
            break;
          }
        case 0: // wrong access number
          {
            this.logger.warn(`${this.logID}submit >> access number ${this.authService.user.accessNumber} is wrong`);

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
                hideAfter: 4000,  // milliseconds
                animation: {
                  type: "slide",
                  duration: 150, // milliseconds (notif)
                },
              });
            } else {
              // clear value
              if (this.accessNumberChild) {
                this.accessNumberChild.writeValue("");
              }
              if (!this.config?.keypadUsed) {
                if (this.keyboard) {
                  this.keyboard.clearInput();
                }
              }

              // show popup
              this.notificationService.show({
                content: `${this.accessNumberName} is wrong.`,
                cssClass: `hiddenNotification ${
                  this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
                }`,
                position: { horizontal: "center", vertical: "top" },
                type: { style: "warning", icon: false },  // none, success, error, warning, info
                hideAfter: 4000,  // milliseconds
                animation: {
                  type: "slide",
                  duration: 150, // milliseconds (notif)
                },
              });
            }

            break;
          }
        case 1: // account OK, not debit
          {
            this.logger.info(`${this.logID}submit >> access number ${this.authService.user.accessNumber} OK, not debit`);

            // check black list
            if (this.config?.checkBlackListUsed) {
              const resp = await this.portalogicService.checkBlackList(this.authService.user.accessCodeID);
              if (resp.count >= 1) {
                this.logger.warn(`${this.logID}submit >> access code ID #${this.authService.user.accessCodeID} is on the black list, deny entry`);
                this.notificationService.show({
                  content: `Entry Denied.  Contact Office.`,
                  cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
                  position: { horizontal: "center", vertical: "top" },
                  type: { style: "warning", icon: false },  // none, success, error, warning, info
                  hideAfter: 4000,  // milliseconds
                  animation: {
                    type: "slide",
                    duration: 150, // milliseconds (notif)
                  },
                });
                break;
              }
            }

            // navigate
            if (this.config?.enterPINscreenUsed) {
              this.router.navigate(["enter-pin"]);
            } else {
              // set data
              this.authService.userLoggedIn = true;

              // emit event
              let data = {
                "access_number": this.authService.user.accessNumber,
                "truck_number": this.authService.user.truckNumber,
              }
              this.socketService.sendEvent(Events.USER_1_LOGGED_IN, data);

              // navigate
              if ((this.config?.StationType == StationTypes.WATER) && this.authService.user.debitAccount) {
                this.router.navigate(["account-volume"]);
              } else {
                this.router.navigate(["enter-volume"]);
              }
            }

            break;
          }
        case 2: // inactive account
          {
            this.logger.warn(`${this.logID}submit >> account owning access number ${this.authService.user.accessNumber} is inactive`);

            this.authService.logout(true, true);
            this.notificationService.show({
              content: "Account is inactive.",
              cssClass: `hiddenNotification ${
                this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
              }`,
              position: { horizontal: "center", vertical: "top" },
              type: { style: "warning", icon: false },  // none, success, error, warning, info
              hideAfter: 4000,  // milliseconds
              animation: {
                type: "slide",
                duration: 150, // milliseconds (notif)
              },
            });

            break;
          }
        case 3: // account OK, debit
          {
            this.logger.info(`${this.logID}submit >> access number ${this.authService.user.accessNumber} OK, is debit`);

            // check black list
            if (this.config?.checkBlackListUsed) {
              const resp = await this.portalogicService.checkBlackList(this.authService.user.accessCodeID);
              if (resp.count >= 1) {
                this.logger.warn(`${this.logID}submit >> access code ID #${this.authService.user.accessCodeID} is on the black list, deny entry`);
                this.notificationService.show({
                  content: `Entry Denied.  Contact Office.`,
                  cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
                  position: { horizontal: "center", vertical: "top" },
                  type: { style: "warning", icon: false },  // none, success, error, warning, info
                  hideAfter: 4000,  // milliseconds
                  animation: {
                    type: "slide",
                    duration: 150, // milliseconds (notif)
                  },
                });
                break;
              }
            }

            if (this.config?.trucksUsed) {
              if (this.authService.user.capacityBalance <= 0) {
                this.logger.warn(`${this.logID}submit >> capacity balance is not positive, so do not allow to login`);

                this.authService.logout(true, true);
                this.notificationService.show({
                  content: "Your capacity balance is too low.",
                  cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
                  position: { horizontal: "center", vertical: "top" },
                  type: { style: "warning", icon: false },  // none, success, error, warning, info
                  hideAfter: 5000,  // milliseconds
                  animation: {
                    type: "slide",
                    duration: 150, // milliseconds (notif)
                  },
                });
              } else if (this.authService.user.capacityBalance < this.authService.user.truckCapacity) {
                this.logger.warn(`${this.logID}submit >> capacity balance is lower than truck's capacity`);

                this.authService.logout(true, true);
                this.notificationService.show({
                  content: "Your capacity balance is lower than your truck's capacity.",
                  cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
                  position: { horizontal: "center", vertical: "top" },
                  type: { style: "warning", icon: false },  // none, success, error, warning, info
                  hideAfter: 5000,  // milliseconds
                  animation: {
                    type: "slide",
                    duration: 150, // milliseconds (notif)
                  },
                });
              } else {
                if (this.config?.enterPINscreenUsed) {
                  this.router.navigate(["enter-pin"]);
                } else {
                  this.logger.warn(`${this.logID}submit >> case unhandled`);
                }
              }
            } else {
              if (this.authService.user.accountBalance <= 0) {
                this.logger.warn(`${this.logID}submit >> account balance is not positive, so do not allow to login`);

                this.authService.logout(true, true);
                this.notificationService.show({
                  content: "Your account balance is too low.",
                  cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
                  position: { horizontal: "center", vertical: "top" },
                  type: { style: "warning", icon: false },  // none, success, error, warning, info
                  hideAfter: 5000,  // milliseconds
                  animation: {
                    type: "slide",
                    duration: 150, // milliseconds (notif)
                  },
                });
              } else {
                if (this.config?.enterPINscreenUsed) {
                  this.router.navigate(["enter-pin"]);
                } else {
                  // set data
                  this.authService.userLoggedIn = true;

                  // emit event
                  let data = {
                    "access_number": this.authService.user.accessNumber,
                    "truck_number": this.authService.user.truckNumber,
                  }
                  this.socketService.sendEvent(Events.USER_1_LOGGED_IN, data);

                  // navigate
                  if ((this.config?.StationType == StationTypes.WATER) && this.authService.user.debitAccount) {
                    this.router.navigate(["account-volume"]);
                  } else {
                    this.router.navigate(["enter-volume"]);
                  }
                  break;
                }
              }
            }

            break;
          }
        case 4: // inactive access number
          {
            this.logger.warn(`${this.logID}submit >> access number ${this.authService.user.accessNumber} is inactive`);

            this.authService.logout(true, true);
            this.notificationService.show({
              content: `${this.accessNumberName} is inactive.`,
              cssClass: `hiddenNotification ${
                this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
              }`,
              position: { horizontal: "center", vertical: "top" },
              type: { style: "warning", icon: false },  // none, success, error, warning, info
              hideAfter: 4000,  // milliseconds
              animation: {
                type: "slide",
                duration: 150, // milliseconds (notif)
              },
            });

            break;
          }
        case 5: // truck missing
          {
            this.logger.warn(`${this.logID}truck missing`);

            this.authService.logout(true, true);
            this.notificationService.show({
              content: "Truck not assigned to access number.",
              cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
              position: { horizontal: "center", vertical: "top" },
              type: { style: "warning", icon: false },  // none, success, error, warning, info
              hideAfter: 5000,  // milliseconds
              animation: {
                type: "slide",
                duration: 150, // milliseconds (notif)
              },
            });

            break;
          }
        case 6: // truck inactive
          {
            this.logger.warn(`${this.logID}truck inactive`);

            this.authService.logout(true, true);
            this.notificationService.show({
              content: "Truck is inactive.",
              cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
              position: { horizontal: "center", vertical: "top" },
              type: { style: "warning", icon: false },  // none, success, error, warning, info
              hideAfter: 4000,  // milliseconds
              animation: {
                type: "slide",
                duration: 150, // milliseconds (notif)
              },
            });

            break;
          }
        default: {
          this.logger.error(`${this.logID}submit >> case unhandled >> accountStatus = ${accountStatus}`);
          this.notificationService.show({
            content: "ERROR >> case unhandled >> accountStatus = " + accountStatus.toString(),
            cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 5000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });
          break;
        }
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

  public accessNumberFocus() {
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
