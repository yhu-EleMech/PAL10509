import { Component, OnInit, ViewEncapsulation, AfterViewInit, OnDestroy } from '@angular/core';
import { Router } from "@angular/router";

// services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";
import { NotificationService } from "@progress/kendo-angular-notification";

// rxjs
import { Subscription } from "rxjs";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { StationTypes } from "../enum/StationTypes";

// other
import { NGXLogger } from 'ngx-logger';
import * as keypress from 'keypress.js';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-countdown',
  templateUrl: './countdown.component.html',
  styleUrls: ['./countdown.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class CountdownComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "CountdownComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  public timeLeft: number = 0;
  timeLeftInterval!: NodeJS.Timeout;
  // subscriptions
  stationFault$: Subscription;
  listener: keypress.Listener = new keypress.Listener();

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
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
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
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
      }
    ]);

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        // navigate
        this.router.navigate(["fault", event.fault]);
      }
    });
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      // set data
      this.timeLeft = this.config?.tankFlushTime;

      // create interval
      this.timeLeftInterval = setInterval(() => {
        if (this.timeLeft > 1) {
          // decrease time left by one second
          this.timeLeft = this.timeLeft - 1;
        } else {
          // navigate (without receipt)
          this.router.navigate(["thank-you", false]);
        }
      }, 1000); // one second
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 143 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();

    // cancel interval
    clearInterval(this.timeLeftInterval);
  }

}
