import { Component, OnInit, ViewEncapsulation, AfterViewInit, OnDestroy, ViewChild, ElementRef } from '@angular/core';
import { Router } from "@angular/router";
import { trigger, transition, useAnimation } from '@angular/animations';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';

// Services
import { PortalogicService, SocketService, AuthService } from "../portalogic.service";

// rxjs
import { Subscription } from "rxjs";

// Interfaces
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { Config } from "../interfaces/config";
import { FlowUpdate } from "../interfaces/websocket/flowUpdate";
import { CardScanned } from "../interfaces/websocket/cardScanned";
import { ProductType } from "../interfaces/ProductType";

// icons
import {
  faExclamationTriangle
} from '@fortawesome/pro-regular-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { NGXLogger } from 'ngx-logger';
import configFile from '../../assets/config.json';
import { environment } from "../../environments/environment";
import { zoomIn, pulse } from 'ng-animate';

@Component({
  selector: 'app-home',
  templateUrl: './home.component.html',
  styleUrls: ['./home.component.scss'],
  encapsulation: ViewEncapsulation.None,
  animations: [
    trigger('zoomIn', [transition('* => *', useAnimation(zoomIn, {
      params: { timing: 1, delay: 0 }
    }))]),
    trigger('pulse', [transition('* => true', useAnimation(pulse))])
  ],
})
export class HomeComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "HomeComponent.";
  private debug: boolean = !environment.production;
  private advDebug: boolean = false;
  public config: Config | undefined = undefined;
  private adminLoginSeq: string = "";
  private adminLoginSeqTarget: string = configFile.adminLogin;
  private logoClickCount: number = 0;
  private pulseIntv: NodeJS.Timer | undefined = undefined;
  // icons
  faExclamationTriangle = faExclamationTriangle;
  // animation
  zoomIn: any;
  pulse: any;
  // fill points
  fillPointNum: number = 0;
  fillPointOneInUse: boolean = false;
  fillPointTwoInUse: boolean = false;
  fillPointAllInUse: boolean = true;
  fillPointShowStopInstructions: boolean = false;
  // dispensing - fill point 1
  fillPointOneReqVol: number = 0;
  flowAcc1: number = 0;
  flowRate1: number = 0;
  flowPH1: number = 0;
  flowConductivity1: number = 0;
  highLevel1: boolean = false;
  sampleInProgress1: boolean = false;
  // dispensing - fill point 2
  fillPointTwoReqVol: number = 0;
  flowAcc2: number = 0;
  flowRate2: number = 0;
  flowPH2: number = 0;
  flowConductivity2: number = 0;
  highLevel2: boolean = false;
  sampleInProgress2: boolean = false;
  // subscriptions
  listener: keypress.Listener = new keypress.Listener();
  stationClosed$: Subscription;
  stationFault$: Subscription;
  flowUpdated$: Subscription;
  flowPointOneComplete$: Subscription;
  flowPointTwoComplete$: Subscription;
  cardScanned$: Subscription;

  @ViewChild('helpModal') helpModalElement!: ElementRef;
  isModalOpen = false;

  constructor(
    private portalogicService: PortalogicService,
    private router: Router,
    private socketService: SocketService,
    private authService: AuthService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
    private notificationService: NotificationService,
  ) {
    // log
    this.logger.info(`${this.logID}constructor >> started`);

    // listen for keys (Note: must run in constructor to capture fast key presses)
    this.listener.register_many([
      { // F1 key (Start)
        "keys": "f1",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F1 key pressed`);

          this.startButtonPressed();
        }
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          // clear admin login sequence
          this.adminLoginSeq = "";

          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> admin login sequence cleared`);
          }
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info("F3 key pressed");

          if (this.config?.homeScreenStartPrintUsed && this.config?.printerUsed) {
            this.socketService.sendEvent(Events.PRINT_LAST_TRUCK_RECEIPT);
          }
        }
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F4 key pressed`);

          // add to admin login sequence
          this.adminLoginSeq += "F4";
        },
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F5 key pressed`);

          // add to admin login sequence
          this.adminLoginSeq += "F5";
        },
      }, { // enter key
        "keys": "enter",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> enter key pressed`);

          // check admin login sequence
          if (this.adminLoginSeq === this.adminLoginSeqTarget) {
            this.adminLogin();
          } else {
            this.logger.warn(`${this.logID}constructor >> incorrect admin login sequence >> adminLoginSeq = ${this.adminLoginSeq}; adminLoginSeqTarget = ${this.adminLoginSeqTarget}`);
          }
        },
      }, { // 1
        "keys": "1",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> 1 key pressed`);
          }

          this.fillPointOneClick();
        },
      }, { // 2
        "keys": "2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> 2 key pressed`);
          }

          this.fillPointTwoClick();
        },
      },
    ]);
    

    // stop inactivity timer
    if (this.authService.inactivityTimer) {
      this.authService.stopInactivityLogOffTimer();
    }

    // set values
    this.fillPointOneInUse = this.authService.fillPointOneInUse;
    this.fillPointTwoInUse = this.authService.fillPointTwoInUse;

    // subscribe to websockets
    this.flowPointOneComplete$ = this.socketService.fillPoint1Complete.subscribe((fillPoint1Complete: boolean) => {
      if (fillPoint1Complete) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> fill point 1 complete`);
        }

        // set data
        this.fillPointOneInUse = false;
        this.authService.fillPointOneInUse = false;

        // handle data
        if (this.fillPointOneInUse || this.fillPointTwoInUse) {
          this.fillPointShowStopInstructions = true;
        } else {
          this.fillPointShowStopInstructions = false;
        }
      }
    });

    this.flowPointTwoComplete$ = this.socketService.fillPoint2Complete.subscribe((fillPoint2Complete: boolean) => {
      if (fillPoint2Complete) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> fill point 2 complete`);
        }

        // set data
        this.fillPointTwoInUse = false;
        this.authService.fillPointTwoInUse = false;

        // handle data
        if (this.fillPointOneInUse || this.fillPointTwoInUse) {
          this.fillPointShowStopInstructions = true;
        } else {
          this.fillPointShowStopInstructions = false;
        }
      }
    });

    this.cardScanned$ = this.socketService.cardScanned.subscribe(async (event: CardScanned) => {
      switch (event.accessNumber) {
        case "-1": // access number does not exist
          {
            this.logger.warn(`${this.logID}constructor >> access number does not exist`);
            this.notificationService.show({
              content: "Access Number does not exist.",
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
        case "-2": // account is inactive
          {
            this.logger.warn(`${this.logID}constructor >> account is inactive`);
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
        case "-3": // balance is not positive
          {
            this.logger.warn(`${this.logID}constructor >> account is debit and has a non-positive balance`);
            this.notificationService.show({
              content: "Account Balance too low.",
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
        case "-4": // access number is inactive
          {
            this.logger.warn(`${this.logID}constructor >> access number is inactive`);
            this.notificationService.show({
              content: "Access Number is inactive.",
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
        case "-5": // truck missing
          {
            this.logger.warn(`${this.logID}constructor >> truck missing`);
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
        case "-6": // truck inactive
          {
            this.logger.warn(`${this.logID}constructor >> truck inactive`);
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
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> access number ${event.accessNumber} prox card swiped`);
          }

          // login
          await this.authService.login(event.accessNumber);

          // change screens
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
            if (this.config?.selectProductTypeScreenUsed) {
              this.router.navigate(["product-type"]);
            } else {  // do not enter PIN or select product type, go straight to dispensing
              // set product type to user default
              this.authService.user.productTypeID = this.authService.user.defaultProductType;

              // get default product type
              const productType: ProductType = await this.portalogicService.getProductType(this.authService.user.productTypeID);

              // set user sub product type
              this.authService.user.subProductTypeID = productType.SubType;

              this.router.navigate(["dispensing"]);
            }
          }
          break;
        }
      }
    });

    this.stationClosed$ = this.socketService.stationClosed.subscribe((stationClosed: boolean) => {
      if (stationClosed) {
        this.logger.info(`${this.logID}constructor >> station closed`);

        this.router.navigate(['closed']);

      }
    });

    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        this.router.navigate(["fault", event.fault]);
      }
    });

    this.flowUpdated$ = this.socketService.flowUpdated.subscribe((event: FlowUpdate) => {
      if (this.advDebug) {
        this.logger.debug(`${this.logID}constructor >> flow updated >> event = ${JSON.stringify(event)}`);
      }

      // set data
      let fillPointNum = event.fillPointNum;

      switch (fillPointNum) {
        case 1: {
          this.flowAcc1 = event.flowAcc;
          this.flowRate1 = event.flowRate;
          this.flowPH1 = event.flowPH;
          this.flowConductivity1 = event.flowConductivity;
          this.highLevel1 = event.highLevel;
          this.sampleInProgress1 = event.sampleInProgress;
          break;
        }
        case 2: {
          this.flowAcc2 = event.flowAcc;
          this.flowRate2 = event.flowRate;
          this.flowPH2 = event.flowPH;
          this.flowConductivity2 = event.flowConductivity;
          this.highLevel2 = event.highLevel;
          this.sampleInProgress2 = event.sampleInProgress;
          break;
        }
        default: {
          this.logger.error(`${this.logID}constructor >> fillPointNum unhandled >> fillPointNum = ${fillPointNum}`);
          break;
        }
      }

      // set fill point all in use
      if (this.fillPointOneInUse && this.fillPointTwoInUse) {
        this.fillPointAllInUse = false;
      } else {
        this.fillPointAllInUse = true;
      }

      // show stop instructions
      if (this.fillPointOneInUse || this.fillPointTwoInUse) {
        this.fillPointShowStopInstructions = true;
      } else {
        this.fillPointShowStopInstructions = false;
      }
    });
  }

  openHelpModal() {
    this.isModalOpen = true;
    document.body.style.overflow = 'hidden'; // Optional: prevent background scrolling
  }
  
  closeHelpModal() {
    this.isModalOpen = false;
    document.body.style.overflow = 'auto';
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      // handle fill points
      if (this.config?.fillPointsUsed) {
        // set data
        this.fillPointOneReqVol = this.authService.fillPointOneEnterVolume;
        this.fillPointTwoReqVol = this.authService.fillPointTwoEnterVolume;

        // testing progress bars
        if (this.config?.designerTesting) {
          // fill point 1
          this.fillPointOneReqVol = 99999;
          this.fillPointOneInUse = true;
          this.flowAcc1 = 99999;
          this.flowRate1 = 25;

          // fill point 2
          this.fillPointTwoReqVol = 99999;
          this.fillPointTwoInUse = false;
          this.flowAcc2 = 99999;
          this.flowRate2 = 25;

          // general
          if (this.fillPointOneInUse && this.fillPointTwoInUse) {
            this.fillPointAllInUse = false;
          } else {
            this.fillPointAllInUse = true;
          }
          if (this.fillPointOneInUse || this.fillPointTwoInUse) {
            this.fillPointShowStopInstructions = true;
          } else {
            this.fillPointShowStopInstructions = false;
          }
        }
      }

      // handle station closed
      if (this.config?.StationOpenClosed) {
        this.router.navigate(['closed']);
      }

      if (!this.config.keypadUsed) {
        this.pulseIntv = setInterval(() => {
          // trigger animation
          this.pulse = true;

          // reset variable for next animation
          setTimeout(() => {
            this.pulse = false;
          }, 1000);
        }, 10000);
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

    // emit new screen (delay needed to wait for websocket to connect)
    setTimeout(() => {
      this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 100 });
    }, 1000);
  }

  public startButtonPressed() {
    if (this.config?.homeScreenStartUsed || this.config?.homeScreenStartPrintUsed) {
      if (!this.config?.fillPointsUsed) {
        this.authService.fillPointNum = 1;
        if (this.config?.paymentScreenUsed) {
          this.router.navigate(['payment-type']);
        } else {
          this.router.navigate(['enter-access-number']);
        }
      }
    }
  }

  public fillPointOneClick() {
    if (this.config?.fillPointsUsed) {
      if (this.fillPointOneInUse) {
        this.logger.warn(`${this.logID}fillPointOneClick >> fill point one in use`);
      } else {
        // set data
        this.authService.fillPointNum = 1;

        // navigate
        if (this.config?.selectLanguageScreenUsed) {
          this.router.navigate(['select-lang']);
        } else {
          this.router.navigate(['enter-access-number']);
        }
      }
    } else {
      this.logger.debug(`${this.logID}fillPointOneClick >> fill points not used`);
    }
  }

  public fillPointTwoClick() {
    if (this.config?.fillPointsUsed) {
      if (this.fillPointTwoInUse) {
        this.logger.warn(`${this.logID}fillPointTwoClick >> fill point two in use`);
      } else {
        // set data
        this.authService.fillPointNum = 2;

        // navigate
        if (this.config?.selectLanguageScreenUsed) {
          this.router.navigate(['select-lang']);
        } else {
          this.router.navigate(['enter-access-number']);
        }
      }
    } else {
      this.logger.debug(`${this.logID}fillPointTwoClick >> fill points not used`);
    }
  }

  public logoClick() {
    if (!this.config?.keypadUsed) {
      // increase counter
      this.logoClickCount += 1;

      // check count
      if (this.logoClickCount >= 3) {
        this.adminLogin();
      }
    }
  }

  public adminLogin() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "ADMIN LOGIN",
      userField: "adminCode",
      userFieldType: "number",
      kbMaxLength: 20,
      returnRoute: "home",
      currentValue: "",
    }

    // navigate
    this.router.navigate(["field-entry"]);
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationClosed$.unsubscribe();
    this.stationFault$.unsubscribe();
    this.flowUpdated$.unsubscribe();
    this.flowPointOneComplete$.unsubscribe();
    this.flowPointTwoComplete$.unsubscribe();
    this.cardScanned$.unsubscribe();

    if (this.pulseIntv) {
      clearInterval(this.pulseIntv);
    }

    // start inactivity timer
    this.authService.startInactivityLogOffTimer();
  }

}
