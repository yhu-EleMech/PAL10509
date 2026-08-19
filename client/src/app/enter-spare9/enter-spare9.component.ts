import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation } from '@angular/core';
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { StationTypes } from "../enum/StationTypes";

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-enter-spare9',
  templateUrl: './enter-spare9.component.html',
  styleUrls: ['./enter-spare9.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterSpare9Component implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterSpare9Component.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  listener: keypress.Listener = new keypress.Listener();
  // subscriptions
  stationFault$: Subscription;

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
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // 1 key
        "keys": "1",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> 1 key pressed`);
          }

          // set data
          this.authService.user.spare9 = 1;

          // navigate
          if (this.config?.StationType == StationTypes.SCALE_DUMP) {
            this.router.navigate(["dispensing"]);
          } else if (this.config?.selectProductTypeScreenUsed) {
            this.router.navigate(["product-type"]);
          } else {
            this.logger.warn(`${this.logID}constructor >> case unhandled`);
          }
        },
      }, { // 2 key
        "keys": "2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> 2 key pressed`);
          }

          // set data
          this.authService.user.spare9 = 2;

          // navigate
          if (this.config?.StationType == StationTypes.SCALE_DUMP) {
            this.router.navigate(["dispensing"]);
          } else if (this.config?.selectProductTypeScreenUsed) {
            this.router.navigate(["product-type"]);
          } else {
            this.logger.warn(`${this.logID}constructor >> case unhandled`);
          }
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
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 130 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
