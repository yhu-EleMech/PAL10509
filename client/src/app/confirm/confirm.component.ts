import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { TransStartedIntf } from "../interfaces/websocket/TransStartedIntf";
import { User } from "../interfaces/User";

// icons
import {
  faArrowLeft,
  faCheck,
  faSignOut,
  faEdit,
  faTrash,
  faPlus,
} from '@fortawesome/pro-regular-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";
import configFile from 'src/assets/config.json';

@Component({
  selector: 'app-confirm',
  templateUrl: './confirm.component.html',
  styleUrls: ['./confirm.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class ConfirmComponent implements OnInit, AfterViewInit, OnDestroy {
  // config
  private logID: string = "ConfirmComponent.";
  private debug: boolean = !environment.production;
  public confirmVolumeUsed: boolean = false;
  public confirmSparesUsed: boolean = true;
  public config: Config | undefined = undefined;
  public configFile = configFile;
  // data
  public user: User | undefined = undefined;
  allowStartButton: boolean = false;
  transStarted: boolean = false;
  public spanishSelected: boolean = false;
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  faEdit = faEdit;
  faTrash = faTrash;
  faPlus = faPlus;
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
    private location: Location,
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

          this.submit();
        },
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          if (this.transStarted) {
            if (this.debug) {
              this.logger.debug(`${this.logID}constructor >> do not logout, transaction started`);
            }
          } else {
            this.authService.logout(true, true);
          }
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F3 key pressed`);

          this.back();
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

    // set data
    this.spanishSelected = this.authService.spanishSelected;
    // this.spanishSelected = true;  // testing
    this.authService.editingValue = false;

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

      this.user = this.authService.user;

      // allow start button
      setTimeout(() => {
        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> start button allowed`);
        }
        this.allowStartButton = true;
      }, 1000);

      // emit new screen
      this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 129 });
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
  }

  // button presses

  public back() {
    this.location.back();
  }

  public async submit() {
    try {
      if (this.allowStartButton) {
        if (this.config?.confirmDispensingScreenUsed) {
          this.router.navigate(["confirm-dispensing"]);
        } else if (this.config?.fillPointsUsed) {
          if (this.transStarted) {
            if (this.debug) {
              this.logger.debug(`${this.logID}submit >> transaction already started`);
            }
          } else {
            // set flip flop
            this.transStarted = true;

            // create data
            let data: TransStartedIntf = {
              "product_type": this.authService.user.productTypeID,
              "product_type_sub_type": this.authService.user.subProductTypeID,
              "requested_volume": this.authService.user.requestedVolume,
              "manifest_number": this.authService.user.manifestNumber,
              "spare1": this.authService.user.spare1,
              "spare2": this.authService.user.spare2,
              "spare3": this.authService.user.spare3,
              "spare4": this.authService.user.spare4,
              "spare5": this.authService.user.spare5,
              "spare9": this.authService.user.spare9,
              "spare12": this.authService.user.spare12,
              "spare13": this.authService.user.spare13,
              "spare14": this.authService.user.spare14,
            };
            this.logger.info(`${this.logID}transaction started; data = ${JSON.stringify(data)}`);

            // send websocket event
            switch (this.authService.fillPointNum) {
              case 1: {
                if (this.authService.user.accessNumber == "999999") {
                  this.socketService.sendEvent(Events.TRANS_1_SET, data);
                  this.router.navigate(["credit-card"]);

                } else {
                  this.socketService.sendEvent(Events.TRANS_1_STARTED, data);
                  this.authService.fillPointOneInUse = true;
                }
                break;
              }
              case 2: {
                this.socketService.sendEvent(Events.TRANS_2_STARTED, data);
                this.authService.fillPointTwoInUse = true;
                break;
              }
              default: {
                this.logger.error(`${this.logID}submit >> fillPointNum unhandled >> fillPointNum = ${this.authService.fillPointNum}`);
                break;
              }
            }

            // set fill point in use
            switch (this.authService.user.fillPointNum) {
              case 1: {
                this.authService.fillPointOneInUse = true;
                break;
              }
              case 2: {
                this.authService.fillPointTwoInUse = true;
                break;
              }
              default: {
                this.logger.error(`${this.logID}submit >> fillPointNum unhandled >> fillPointNum = ${this.authService.user.fillPointNum}`);
                break;
              }
            }

            // logout
            this.authService.logout(true, false);
          }
        } else if (this.confirmSparesUsed) {
          if (this.authService.user.spare1 || this.authService.user.spare2 || this.authService.user.spare3 || this.authService.user.spare4 || this.authService.user.spare5) {
            // navigate
            this.router.navigate(["dispensing"]);
          } else {
            this.notificationService.show({
              content: "You must enter at least one value.",
              cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
              position: { horizontal: "center", vertical: "top" },
              type: { style: "warning", icon: false },  // none, success, error, warning, info
              hideAfter: 3000,  // milliseconds
              animation: {
                type: "slide",
                duration: 150, // milliseconds (notif)
              },
            });
          }
        } else {
          // navigate
          this.router.navigate(["dispensing"]);
        }
      } else {
        if (this.debug) {
          this.logger.debug(`${this.logID}submit >> start button not allowed yet`);
        }
      }
    } catch (error: any) {
      this.logger.error(`${this.logID}submit >> error = ${error}`);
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

  /// edit

  public editSpare1() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare1"]);
  }

  public editSpare2() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare2"]);
  }

  public editSpare3() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare3"]);
  }

  public editSpare4() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare4"]);
  }

  public editSpare5() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare5"]);
  }

  public editSpare12() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare12"]);
  }

  public editSpare13() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare13"]);
  }

  public editSpare14() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-spare14"]);
  }

  public editProductType() {
    this.authService.editingValue = true;
    this.router.navigate(["product-type"]);
  }

  public editReqVol() {
    this.authService.editingValue = true;
    this.router.navigate(["enter-volume"]);
  }

  /// delete

  public deleteSpare1() {
    this.authService.user.spare1 = 0;
  }

  public deleteSpare2() {
    this.authService.user.spare2 = 0;
  }

  public deleteSpare3() {
    this.authService.user.spare3 = 0;
  }

  public deleteSpare4() {
    this.authService.user.spare4 = 0;
  }

  public deleteSpare5() {
    this.authService.user.spare5 = 0;
  }

  /// add

  public addSpare1() {
    this.router.navigate(["enter-spare1"]);
  }

  public addSpare2() {
    this.router.navigate(["enter-spare2"]);
  }

  public addSpare3() {
    this.router.navigate(["enter-spare3"]);
  }

  public addSpare4() {
    this.router.navigate(["enter-spare4"]);
  }

  public addSpare5() {
    this.router.navigate(["enter-spare5"]);
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
