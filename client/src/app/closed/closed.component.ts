import { Component, OnInit, ViewEncapsulation, AfterViewInit, OnDestroy } from '@angular/core';
import { Router } from "@angular/router";

// rxjs
import { Subscription } from "rxjs";

// Services
import { PortalogicService, SocketService, AuthService } from "../portalogic.service";
import { NotificationService } from "@progress/kendo-angular-notification";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";

// other
import { NGXLogger } from 'ngx-logger';
import * as keypress from 'keypress.js';
import { environment } from "../../environments/environment";
import configFile from 'src/assets/config.json';

@Component({
  selector: 'app-closed',
  templateUrl: './closed.component.html',
  styleUrls: ['./closed.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class ClosedComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "ClosedComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  private adminLoginSeq: string = "";
  private adminLoginSeqTarget: string = configFile.adminLogin;
  // other
  listener: keypress.Listener = new keypress.Listener();
  stationClosed$: Subscription;
  stationFault$: Subscription;

  constructor(
    private portalogicService: PortalogicService,
    private router: Router,
    private socketService: SocketService,
    private notificationService: NotificationService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
    private authService: AuthService,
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
          } else {
            this.logger.warn(`${this.logID}constructor >> incorrect admin login sequence >> adminLoginSeq = ${this.adminLoginSeq}; adminLoginSeqTarget = ${this.adminLoginSeqTarget}`);
          }
        },
      }
    ]);

    // stop inactivity timer
    if (this.authService.inactivityTimer) {
      this.authService.stopInactivityLogOffTimer();
    }

    // subscribe to websockets
    this.stationClosed$ = this.socketService.stationClosed.subscribe((stationClosed: boolean) => {
      if (!stationClosed) {
        this.logger.info(`${this.logID}constructor >> station open`);

        // show popup
        this.notificationService.show({
          content: "Station Open.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "bottom" },  // left/center/right, top/bottom
          type: { style: "info", icon: false },  // none, success, error, warning, info
          hideAfter: 3000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // navigate
        this.authService.logout(true, true);
      }
    });

    this.stationFault$ = this.socketService.stationFault.subscribe((data: any) => {
      if (data.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; data = ${JSON.stringify(data.fault)}`);

        this.router.navigate(['fault', data.fault]);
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

    // show popup
    this.notificationService.show({
      content: "Station Closed.",
      cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
      position: { horizontal: "center", vertical: "bottom" },  // left/center/right, top/bottom
      type: { style: "info", icon: false },  // none, success, error, warning, info
      hideAfter: 3000,  // milliseconds
      animation: {
        type: "slide",
        duration: 150, // milliseconds (notif)
      },
    });

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 117 });
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }

    this.listener.destroy();
    this.stationClosed$.unsubscribe();
    this.stationFault$.unsubscribe();

    // start inactivity timer
    this.authService.startInactivityLogOffTimer();
  }

}
