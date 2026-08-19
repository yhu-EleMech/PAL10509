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

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-tank-flush',
  templateUrl: './tank-flush.component.html',
  styleUrls: ['./tank-flush.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class TankFlushComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "TankFlushComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  fillPointNum: number = 0;
  requestedVolume: number = 0;
  allowButtons: boolean = false;
  transStarted: boolean = false;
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

          if (this.allowButtons) {
            this.socketService.sendEvent(Events.FLUSH_TANK_YES);

            // navigate
            this.router.navigate(["countdown"]);
          } else {
            if (this.debug) {
              this.logger.debug(`${this.logID}submit >> start button not allowed yet`);
            }
          }
        },
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          if (this.allowButtons) {
            this.socketService.sendEvent(Events.FLUSH_TANK_NO);

            // navigate
            this.router.navigate(["thank-you", false]);
          } else {
            if (this.debug) {
              this.logger.debug(`${this.logID}constructor >> stop button not allowed yet`);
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

    // allow start button, avoid issues arising from pressing buttons too fast
    setTimeout(() => {
      if (this.debug) {
        this.logger.debug(`${this.logID}constructor >> start button allowed`);
      }
      this.allowButtons = true;
    }, 1000);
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 142 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
