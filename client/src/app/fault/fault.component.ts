import { Component, OnInit, ViewEncapsulation, AfterViewInit, OnDestroy } from '@angular/core';
import { Router, ActivatedRoute, ParamMap } from "@angular/router";

// services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";
import { NotificationService } from "@progress/kendo-angular-notification";

// rxjs
import { Subscription } from "rxjs";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";

// other
import { environment } from "../../environments/environment";
import * as _ from "lodash";
import { NGXLogger } from 'ngx-logger';
import * as keypress from 'keypress.js';
import configFile from '../../assets/config.json';

@Component({
  selector: 'app-fault',
  templateUrl: './fault.component.html',
  styleUrls: ['./fault.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class FaultComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "FaultComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  faults: Array<string> = [];
  private adminLoginSeq: string = "";
  private adminLoginSeqTarget: string = configFile.adminLogin;
  // subscriptions
  stationFault$: Subscription;
  stationRecovered$: Subscription;
  listener: keypress.Listener = new keypress.Listener();

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private route: ActivatedRoute,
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
            this.adminLogin();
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
    this.stationRecovered$ = this.socketService.stationRecovered.subscribe((stationRecovered: boolean) => {
      if (stationRecovered) {
        this.logger.info(`${this.logID}constructor >> station recovered`);

        this.router.navigate(["home"]);
      }
    });

    this.stationFault$ = this.socketService.stationFault.subscribe((event: any) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        const fault = event.fault;
        this.faults = _.union([fault], this.faults);
      } else {
        const fault = event.fault;

        this.logger.info(`${this.logID}constructor >> station fault cleared >> fault = ${fault}`);

        this.faults = this.faults.filter(function (e) { return e !== fault });
      }
    });
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      // reset fill points
      if (this.config?.fillPointsUsed) {
        this.authService.fillPointOneInUse = false;
        this.authService.fillPointTwoInUse = false;
      }

      // get fault message
      if (this.config?.designerTesting) {
        this.faults.push("Station Permissive Lost");
        // this.faults.push("System Cleanup In Progress");
        //this.faults.push("Sampler Full");
      } else {
        const message = this.route.snapshot.params["msg"];
        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> message = ${message}`);
        }
        if (message) {
          this.faults = _.union([message], this.faults);
        } else {
          this.faults = _.union(["Unknown"], this.faults);
        }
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

  public adminLogin() {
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
  }

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 116 });

    // show popup
    this.notificationService.show({
      content: "Station Fault.",
      cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
      position: { horizontal: "center", vertical: "bottom" },  // left/center/right, top/bottom
      type: { style: "warning", icon: false },  // none, success, error, warning, info
      hideAfter: 3000,  // milliseconds
      animation: {
        type: "slide",
        duration: 150, // milliseconds (notif)
      },
    });

    // log user out if logged in, but do not navigate home
    if (this.authService.userLoggedIn) {
      this.authService.logout(false, true);
    }
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    if (this.stationFault$) {
      this.stationFault$.unsubscribe();
    }
    if (this.stationRecovered$) {
      this.stationRecovered$.unsubscribe();
    }
    this.listener.destroy();

    // start inactivity timer
    this.authService.startInactivityLogOffTimer();
  }

}
