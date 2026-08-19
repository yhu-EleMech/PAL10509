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
import { StationTypes } from "../enum/StationTypes";

// other
import { NGXLogger } from 'ngx-logger';
import * as keypress from 'keypress.js';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-thank-you',
  templateUrl: './thank-you.component.html',
  styleUrls: ['./thank-you.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class ThankYouComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "ThankYouComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  screenTimeout: number = 5000; // milliseconds
  changeScreenTimeout!: NodeJS.Timeout;
  showReceiptText: boolean = false;
  showDelayedReceiptText: boolean = false;
  showReturnToScaleText: boolean = false;
  showCustomMessage: boolean = false;
  showRegularText: boolean = false;
  public receiptChosen: boolean = false;
  public customMessage: string = "";
  // subscriptions
  stationFault$: Subscription;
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

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        // cancel screen change
        clearTimeout(this.changeScreenTimeout);

        // navigate
        this.router.navigate(["fault", event.fault]);
      }
    });
  }

  async ngOnInit() {
    try {
      // get route data
      const receipt: string = this.route.snapshot.params.receipt || "false";
      this.receiptChosen = JSON.parse(receipt); // convert boolean string to boolean
      this.customMessage = this.route.snapshot.params.custom_msg || "";

      // get config
      this.config = await this.portalogicService.getConfig();

      if (this.customMessage) {
        this.screenTimeout = 7000;
        this.showCustomMessage = true;
      } else {
        if (this.config?.printerUsed) {
          if (this.config?.autoPrintReceipt) {
            if (this.config?.StationType == StationTypes.SCALE) {
              this.showDelayedReceiptText = true;
            } else if (!this.config?.fillPointsUsed) {
              this.showReceiptText = true;
            }
          } else {
            if (this.receiptChosen) {
              this.showReceiptText = true;
            } else {
              this.showRegularText = true;
            }
          }
        } else {
          this.showRegularText = true;
        }
      }

      if (!this.config?.designerTesting) {
        this.changeScreenTimeout = setTimeout(() => {
          this.authService.logout(true, true);
        }, this.screenTimeout);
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 115 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
