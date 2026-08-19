import { Component, OnInit, OnDestroy } from '@angular/core';

// Services
import { NotificationService, NotificationRef } from "@progress/kendo-angular-notification";
import { SocketService, PortalogicService, AuthService } from "./portalogic.service";

// Interfaces
import { Config } from "./interfaces/config";

// rxjs
import { Subscription } from "rxjs";

// Other
import { Events } from "./enum/Events";
import { NGXLogger } from 'ngx-logger';
import { environment } from "../environments/environment";

@Component({
  selector: 'app-root',
  templateUrl: './app.component.html',
  styleUrls: ['./app.component.scss']
})
export class AppComponent implements OnInit, OnDestroy {
  private logID: string = "AppComponent.";
  private debug: boolean = !environment.production;
  advDebug: boolean = false;
  public config: Config | undefined = undefined;
  websocketDisconnected: boolean = false;
  websocketErrorNotif!: NotificationRef;
  // subscriptions
  flowPointOneComplete$: Subscription;
  flowPointTwoComplete$: Subscription;

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private notificationService: NotificationService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
    private authService: AuthService,
  ) {
    this.logger.info(`${this.logID}constructor >> app started`);

    // hide cursor for production
    if (environment.production) {
      document.body.style.cursor = "none";
    }

    // subscribe to websockets
    this.flowPointOneComplete$ = this.socketService.fillPoint1Complete.subscribe((fillPoint1Complete: boolean) => {
      if (fillPoint1Complete) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> fill point 1 complete`);
        }

        // set data
        this.authService.fillPointOneInUse = false;
      }
    });

    this.flowPointTwoComplete$ = this.socketService.fillPoint2Complete.subscribe((fillPoint2Complete: boolean) => {
      if (fillPoint2Complete) {
        if (this.debug) {
          this.logger.debug(`${this.logID}constructor >> fill point 2 complete`);
        }

        // set data
        this.authService.fillPointTwoInUse = false;
      }
    });
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();
      if (this.config?.enterSpare5ScreenUsed) {
        await this.portalogicService.getFillPoints();
      }
      // connect to websocket server
      if (!this.config?.designerTesting) {
        this.socketService.connect();
      }

      this.socketService.wsClosed.subscribe((wsClosed: boolean) => {
        if (wsClosed) {
          if (!this.websocketDisconnected && !this.config?.designerTesting) {
            this.logger.error(`${this.logID}ngOnInit >> websocket disconnected`);
            this.websocketDisconnected = true;

            // show error popup
            this.websocketErrorNotif = this.notificationService.show({
              content: "Websocket disconnected.",
              cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
              position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
              type: { style: "error", icon: false },  // none, success, error, warning, info
              closable: true,
              animation: {
                type: "fade",
                duration: 150, // milliseconds (notif)
              },
            });
          }
        } else {
          if (this.websocketDisconnected) {
            this.logger.info(`${this.logID}ngOnInit >> websocket connected`);
            this.websocketDisconnected = false;

            // hide error notification
            this.websocketErrorNotif.hide();

            // show success notification
            this.notificationService.show({
              content: "Websocket reconnected.",
              cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
              position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
              type: { style: "success", icon: false },  // none, success, error, warning, info
              hideAfter: 5000,  // milliseconds
              animation: {
                type: "fade",
                duration: 150, // milliseconds (notif)
              },
            });
          }
        }
      });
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

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.flowPointOneComplete$.unsubscribe();
    this.flowPointTwoComplete$.unsubscribe();
  }

}
