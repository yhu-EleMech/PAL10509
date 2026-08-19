import { Component } from '@angular/core';

// rxjs
import { Subscription } from "rxjs";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";

// Other
import * as keypress from 'keypress.js';
import { environment } from "../../environments/environment";
import { AuthService, SocketService } from '../portalogic.service';
import { NotificationRef, NotificationService } from '@progress/kendo-angular-notification';
import { Router } from '@angular/router';
import { NGXLogger } from 'ngx-logger';
import { TransStartedIntf } from '../interfaces/websocket/TransStartedIntf';

@Component({
  selector: 'app-credit-card',
  templateUrl: './credit-card.component.html',
  styleUrls: ['./credit-card.component.scss']
})
export class CreditCardComponent {
  private logID: string = "EnterVolumeComponent.";
  private debug: boolean = !environment.production;
  public text: string = "Insert Card";
  public config: Config | undefined = undefined;
  // subscriptions
  listener: keypress.Listener = new keypress.Listener();
  stationFault$: Subscription;
  ccTransAuthOK$: Subscription;
  ccTransAuthDecline$: Subscription;
  ccTransAuthorizing$: Subscription;
  ccErrorNotif!: NotificationRef;
  
  constructor(
    private authService: AuthService,
    private socketService: SocketService,
    private notificationService: NotificationService,
    private router: Router,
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
        },
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);
          //this.authService.logout(true, true);
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F3 key pressed`);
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

          //this.submit();
        },
      }
    ]);

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        this.router.navigate(["fault", event.fault]);
      }
    });

    this.ccTransAuthOK$ = this.socketService.ccTransAuthOK.subscribe((ccTransAuthOK: boolean) => {
      if (ccTransAuthOK) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> credit card transaction authorized`);
        }
        this.authService.fillPointOneInUse = true;
        this.router.navigate(["dispensing"])
      }
    });

    this.ccTransAuthDecline$ = this.socketService.ccTransAuthDecline.subscribe((ccTransAuthDecline: boolean) => {
      if (ccTransAuthDecline) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> credit card transaction declined`);
        }
        // show error popup
        this.ccErrorNotif = this.notificationService.show({
          content: "Payment failed. Please try again.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
          type: { style: "error", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "fade",
            duration: 150, // milliseconds (notif)
          },
        });
        this.authService.logout(true, true);
      }
    })

    this.ccTransAuthorizing$ = this.socketService.ccTransAuthorizing.subscribe((ccTransAuthorizing: boolean) => {
      this.text = "Authorizing...";
    })
  }

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }
    setTimeout( () => {
      this.socketService.sendEvent(Events.CREDIT_CARD_TRANS);
      this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 5 });
    }, 500);
  }

  public logout() {
    this.authService.logout(true, true);
  }

  ngOnDestroy(): void {
    // unsubscribe
    this.ccTransAuthOK$.unsubscribe();
    this.ccTransAuthDecline$.unsubscribe();
    this.ccTransAuthorizing$.unsubscribe();
    this.stationFault$.unsubscribe();
    this.listener.destroy();
  }
}
