import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation } from '@angular/core';
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// rxjs
import { Subscription } from "rxjs";

// icons
import { faStop, faPlay, faPause } from '@fortawesome/free-solid-svg-icons';
import { faSignOut } from '@fortawesome/pro-regular-svg-icons';

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { FlowUpdate } from "../interfaces/websocket/flowUpdate";
import { StationTypes } from "../enum/StationTypes";
import { TransStartedIntf } from "../interfaces/websocket/TransStartedIntf";

// Other
import * as keypress from 'keypress.js';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-dispensing',
  templateUrl: './dispensing.component.html',
  styleUrls: ['./dispensing.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class DispensingComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "DispensingComponent.";
  private debug: boolean = !environment.production;
  advDebug: boolean = false;
  public config: Config | undefined = undefined;
  title: string = "";
  listener: keypress.Listener = new keypress.Listener();
  // dispensing
  flowAcc: number = 0;
  flowRate: number = 0;
  flowPH: number = 0;
  flowConductivity: number = 0;
  // status
  loading: boolean = false;
  flowStarted: boolean = false;
  flowPaused: boolean = false;
  showFlowAcc: boolean = false;
  highLevel: boolean = false;
  sampleInProgress: boolean = false;
  /// Dispensing
  fillPointNum: number = 0;
  // icons
  public faStop = faStop;
  public faPlay = faPlay;
  public faPause = faPause;
  public faSignOut = faSignOut;
  // Subscriptions
  flowUpdated$: Subscription;
  stationFault$: Subscription;
  transComplete$: Subscription;
  waterStopPressed$: Subscription;

  // Counter for F2/Stop btn
  private f2PressCount: number = 0;

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private notificationService: NotificationService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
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

          if (this.loading) {
            this.logger.info(`${this.logID}constructor >> F1 key >> still loading`);
            return;
          }

          // start flow if it has not already
          if (this.flowStarted) {
            if (this.flowPaused) {
              this.restartDispensing();
            } else {
              this.loading = true;
              this.title = "DISPENSING STARTED";
              this.socketService.sendEvent(Events.START_BTN_PRESSED);

              // reset loading
              setTimeout(() => {
                this.loading = false;
              }, 2000);
            }
          } else {
            this.startDispensing();
          }
        },
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          if (this.loading) {
            this.logger.info(`${this.logID}constructor >> F2 key >> still loading`);
            return;
          }

          // Execute the shared stop button behavior
          this.handleStopButtonPress();
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F3 key pressed`);

          if (this.loading) {
            this.logger.info(`${this.logID}constructor >> F3 key >> still loading`);
            return;
          }

          this.socketService.sendEvent(Events.PAUSE_BTN_PRESSED);
          
          // Update pause state
          if (this.config?.StationType == StationTypes.WATER) {
            if (this.flowStarted && !this.flowPaused) {
              this.flowPaused = true;
              this.title = "DISPENSING PAUSED";
            }
          }
        },
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
      },
    ]);

    // stop inactivity timer
    if (this.authService.inactivityTimer) {
      this.authService.stopInactivityLogOffTimer();
    }

    // subscribe to websockets
    this.flowUpdated$ = this.socketService.flowUpdated.subscribe((event: FlowUpdate) => {
      if (this.advDebug) {
        this.logger.debug(`${this.logID}constructor >> flow updated >> event = ${JSON.stringify(event)}`);
      }

      // set event
      if (!this.config?.designerTesting) {
        if (this.highLevel && !event.highLevel) {
          this.notificationService.show({
            content: "High level cleared.  Valve re-opened.",
            cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },
            type: { style: "info", icon: false },  // none, success, error, warning, info
            hideAfter: 5000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });
        }

        this.flowAcc = Math.trunc(event.flowAcc);
        this.flowRate = Math.trunc(event.flowRate);
        this.flowPH = +event.flowPH.toFixed(2);
        this.flowConductivity = +event.flowConductivity.toFixed(2);
        this.highLevel = event.highLevel;
        this.sampleInProgress = event.sampleInProgress;
      }
    });

    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        this.router.navigate(["fault", event.fault]);
      }
    });

    this.transComplete$ = this.socketService.transComplete.subscribe((transComplete: boolean) => {
      if (transComplete) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> transaction complete`);
        }

        // navigate
        if (this.config?.StationType == StationTypes.SCALE_DUMP) {
          this.router.navigate(["thank-you", false, "RETURN TO SCALE"]);
        } else if (this.config?.StationType == StationTypes.WATER) {
          this.router.navigate(["receipt"]);
        } else if (this.config?.printerUsed) {
          if (this.config?.autoPrintReceipt) {
            this.router.navigate(["thank-you", true]);
          } else {
            this.router.navigate(["receipt"]);
          }
        } else {
          this.router.navigate(["thank-you", false]);
        }
      }
    });

    this.waterStopPressed$ = this.socketService.waterStopPressed.subscribe(() => {
      this.pauseDispensing();
    });
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      // handle dump/fill station
      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();

        this.flowAcc = 99999;
        this.flowRate = 999;
        this.flowPH = 9.99;
        this.flowConductivity = 99999;
        this.highLevel = false;
        this.sampleInProgress = false;

        this.title = "PRESS START WHEN READY TO DISPENSE";

        //this.flowStarted = true;
        //this.startDispensing();
      } else if ((this.config?.StationType == StationTypes.DUMP) || (this.config?.StationType == StationTypes.SCALE_DUMP)) {
        this.title = "READY TO RECEIVE WASTE";
      } else if (this.config?.StationType == StationTypes.WATER) {
        this.title = "PRESS START WHEN READY TO DISPENSE";
      } else {
        this.logger.warn(`${this.logID}ngOnInit >> case unhandled`);
      }

      // automatically start transaction or allow start button to be pressed
      if (this.config?.autoFlowStart) {
        setTimeout(() => {
          this.startDispensing();
        }, 1000);

        // automatically end transaction
        if (this.config?.autoFlowEnd) {
          setTimeout(() => {
            this.stopDispensing();
          }, 3000);
        }
      } else {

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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 113 });
  }

  // Shared method for handling the Stop button press (F2 or UI Stop btn)
  handleStopButtonPress() {
    this.logger.info(`${this.logID}handleStopButtonPress >> stop button pressed`);

    if (this.loading) {
      this.logger.info(`${this.logID}handleStopButtonPress >> still loading`);
      return;
    }

    // logout user if flow was not started
    if (!this.config?.autoFlowStart && !this.flowStarted) {
      this.authService.logout(true, true);
      return;
    }

    // Check if this is first or second press while flow is active
    if (this.flowPaused) {
      // Second press while paused - stop dispensing
      this.logger.info(`${this.logID}handleStopButtonPress >> second press - stopping dispensing`);
      this.stopDispensing();
      this.f2PressCount = 0; // Reset counter
    } else {
      // First press - pause dispensing
      this.logger.info(`${this.logID}handleStopButtonPress >> first press - pausing dispensing`);
      this.pauseDispensing();
    }
  }

  startDispensing() {
    // set status
    this.loading = true;
    this.flowStarted = true;
    this.showFlowAcc = true;
    this.authService.user.flowStarted = true;

    // set title
    if ((this.config?.StationType == StationTypes.DUMP) || (this.config?.StationType == StationTypes.SCALE_DUMP)) {
      this.title = "RECEIVING WASTE";
    } else if (this.config?.StationType == StationTypes.WATER) {
      this.title = "DISPENSING STARTED";
      this.flowPaused = false;
    } else {
      this.logger.warn(`${this.logID}startDispensing >> case unhandled`);
    }

    // start transaction
    const data: TransStartedIntf = {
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
    }
    this.logger.info(`${this.logID}startDispensing >> transaction started; data = ${JSON.stringify(data)}`);
    switch (this.authService.fillPointNum) {
      case 1: {
        this.socketService.sendEvent(Events.TRANS_1_STARTED, data);
        break;
      }
      case 2: {
        this.socketService.sendEvent(Events.TRANS_2_STARTED, data);
        break;
      }
      default: {
        this.logger.error(`${this.logID}startDispensing >> fillPointNum unhandled >> fillPointNum = ${this.authService.fillPointNum}`);
        break;
      }
    }

    // reset loading
    setTimeout(() => {
      this.loading = false;
    }, 2000);
  }

  pauseDispensing() {
    if (this.config?.StationType == StationTypes.WATER) {
      // set status
      this.loading = true;

      // send event
      this.socketService.sendEvent(Events.PAUSE_BTN_PRESSED);

      // set variables
      this.title = "DISPENSING PAUSED";
      this.flowPaused = true;

      // reset loading
      setTimeout(() => {
        this.loading = false;
      }, 2000);
    }
  }

  stopDispensing() {
    // set status
    this.loading = true;

    // send event
    this.socketService.sendEvent(Events.STOP_BTN_PRESSED);

    // navigate
    if (this.config?.StationType == StationTypes.SCALE_DUMP) {
      this.router.navigate(["thank-you", false, "RETURN TO SCALE"]);
    } else if (this.config?.StationType == StationTypes.WATER) {
      this.router.navigate(["receipt"]);
    } else if (this.config?.printerUsed) {
      if (this.config?.autoPrintReceipt) {
        this.router.navigate(["thank-you", true]);
      } else {
        this.router.navigate(["receipt"]);
      }
    } else {
      this.router.navigate(["thank-you", false]);
    }
  }

  restartDispensing() {
    if (this.config?.StationType == StationTypes.WATER) {
      // set status
      this.loading = true;

      // send event
      this.socketService.sendEvent(Events.START_BTN_PRESSED);

      // set variables
      this.title = "DISPENSING STARTED";
      this.flowPaused = false;

      // reset loading
      setTimeout(() => {
        this.loading = false;
      }, 2000);
    }
  }

  // UI Stop btn functions same as F2
  public handleStopButton() {
    this.logger.info(`${this.logID}handleStopButton >> UI stop button clicked`);
    if (this.flowStarted) {
      this.handleStopButtonPress();
    } else {
      this.authService.logout(true, true);
    }
  }

  // Keep original logout method for any other code that might be using it
  public logout() {
    this.handleStopButton();
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();

    this.flowUpdated$.unsubscribe();
    this.stationFault$.unsubscribe();
    this.transComplete$.unsubscribe();
    this.waterStopPressed$.unsubscribe();

    // start inactivity timer
    this.authService.startInactivityLogOffTimer();
  }
}