import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { StationTypes } from '../enum/StationTypes';

// icons
import {
  faSignOut,
} from '@fortawesome/pro-regular-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-confirm',
  templateUrl: './receipt.component.html',
  styleUrls: ['./receipt.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class ReceiptComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "ReceiptComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  public loading: boolean = true;
  // data
  public fillPointNum: number = 0;
  public requestedVolume: number = 0;
  public debitAccount: boolean = false;
  public orderVolume: number = 0;
  public newBalance: number = 0;
  // icons
  faSignOut = faSignOut;
  // subscriptions
  listener: keypress.Listener = new keypress.Listener();
  stationFault$: Subscription;
  noFLowLogOff$: Subscription;
  transTimeLimit$: Subscription;
  lowPh$: Subscription;
  highPh$: Subscription;

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    public authService: AuthService,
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

          if (!this.loading) {
            this.socketService.sendEvent(Events.PRINT_RECEIPT);

            // navigate
            if (this.config?.tankFlushScreenUsed) {
              this.router.navigate(["tank-flush"]);
            } else {
              this.router.navigate(["thank-you", true]);
            }
          }
        },
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          if (!this.loading) {
            // navigate
            if (this.config?.tankFlushScreenUsed) {
              this.router.navigate(["tank-flush"]);
            } else {
              this.router.navigate(["thank-you", false]);
            }
          }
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
      },
    ]);

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        this.router.navigate(["fault", event.fault]);
      }
    });

    /// skip the receipt yes/no question for the following alarms
    this.noFLowLogOff$ = this.socketService.noFLowLogOff.subscribe((noFLowLogOff: boolean) => {
      if (noFLowLogOff) {
        this.logger.info(`${this.logID}constructor >> no flow logoff`);

        // show popup
        this.notificationService.show({
          content: "No Flow Time Limit Reached.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // logout after a time to prevent keypress listener issues
        setTimeout(() => {
          this.authService.logout(true, true);
        }, 1000);
      }
    });

    this.transTimeLimit$ = this.socketService.transTimeLimit.subscribe((transTimeLimit: boolean) => {
      if (transTimeLimit) {
        this.logger.info(`${this.logID}constructor >> transaction time limit reached`);

        // show popup
        this.notificationService.show({
          content: "Transaction Time Limit Reached.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // logout after a time to prevent keypress listener issues
        setTimeout(() => {
          this.authService.logout(true, true);
        }, 1000);
      }
    });

    this.lowPh$ = this.socketService.lowPh.subscribe((lowPh: boolean) => {
      if (lowPh) {
        this.logger.info(`${this.logID}constructor >> low Ph Alarm`);

        // show popup
        this.notificationService.show({
          content: "Low pH Alarm.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // logout after a time to prevent keypress listener issues
        setTimeout(() => {
          this.authService.logout(true, true);
        }, 1000);
      }
    });

    this.highPh$ = this.socketService.highPh.subscribe((highPh: boolean) => {
      if (highPh) {
        this.logger.info(`${this.logID}constructor >> high pH Alarm`);

        // show popup
        this.notificationService.show({
          content: "High pH Alarm.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // logout after a time to prevent keypress listener issues
        setTimeout(() => {
          this.authService.logout(true, true);
        }, 1000);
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

      this.fillPointNum = this.authService.user.fillPointNum;
      this.requestedVolume = this.authService.user.requestedVolume;
      this.debitAccount = this.authService.user.debitAccount;

      // allow button presses, avoid issues arising from pressing buttons too fast
      setTimeout(async () => {
        try {
          // get new account balance
          if (this.config?.designerTesting) {
            this.orderVolume = 99999;
            this.newBalance = 99999;
          } else if (this.config?.StationType == StationTypes.WATER) {
            // get last order
            const order = await this.portalogicService.getLastOrder();

            // set data
            this.orderVolume = order.Volume;
            if (this.debitAccount) {
              this.newBalance = Math.max(0, this.authService.user.accountBalance - order.Volume) || 0;
            }
          }

          this.loading = false;
        } catch (error: any) {
          this.loading = false;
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
      }, 2000);
    } catch (error: any) {
      this.loading = false;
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

  public logout() {
    this.authService.logout(true, true);
  }

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 114 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();

    this.noFLowLogOff$.unsubscribe();
    this.transTimeLimit$.unsubscribe();
    this.lowPh$.unsubscribe();
    this.highPh$.unsubscribe();
  }

}
