import { Component, OnInit, ViewEncapsulation, AfterViewInit, OnDestroy } from '@angular/core';
import { Router, ActivatedRoute } from "@angular/router";

// services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";
import { NotificationService } from "@progress/kendo-angular-notification";

// rxjs
import { Subscription } from "rxjs";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { ScaleReadOKIntf } from "../interfaces/websocket/ScaleReadOKIntf";

// other
import { NGXLogger } from 'ngx-logger';
import * as keypress from 'keypress.js';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-please-wait',
  templateUrl: './please-wait.component.html',
  styleUrls: ['./please-wait.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class PleaseWaitComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "PleaseWaitComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  private scaleRecordsCount: number;
  // subscriptions
  stationFault$: Subscription;
  scaleReadError$: Subscription;
  scaleReadOK$: Subscription;
  listener: keypress.Listener = new keypress.Listener();

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private route: ActivatedRoute,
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

    this.scaleRecordsCount = Number(this.route.snapshot.params.scaleRecordsCount) || 0;

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        // navigate
        this.router.navigate(["fault", event.fault]);
      }
    });

    this.scaleReadError$ = this.socketService.scaleReadError.subscribe((scaleReadError: boolean) => {
      if (scaleReadError) {
        this.logger.warn(`${this.logID}constructor >> scale read error`);

        // show popup
        this.notificationService.show({
          content: "Scale read error.  Please try again.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "error", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // logout
        this.authService.logout(true, true);
      }
    });

    this.scaleReadOK$ = this.socketService.scaleReadOK.subscribe((event: ScaleReadOKIntf) => {
      this.logger.info(`${this.logID}constructor >> scale read OK; weight = ${event.weight}`);

      // navigate
      if (this.scaleRecordsCount) {
        if (this.config?.printerUsed) {
          if (this.config?.autoPrintReceipt) {
            this.router.navigate(["thank-you", true]);
          } else {
            this.router.navigate(["receipt"]);
          }
        } else {
          this.router.navigate(["thank-you", false]);
        }
      } else {
        this.router.navigate(["thank-you", false, "PROCEED TO DUMP STATION"]);
      }
    });
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 132 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
    this.scaleReadError$.unsubscribe();
    this.scaleReadOK$.unsubscribe();
  }

}
