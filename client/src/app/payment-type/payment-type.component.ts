import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { PortalogicService, AuthService, SocketService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { StationTypes } from "../enum/StationTypes";

// icons
import {
  faArrowLeft,
  faCheck,
  faSignOut,
} from '@fortawesome/pro-regular-svg-icons';

// keyboard
import Keyboard from "simple-keyboard";

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-payment-type',
  templateUrl: './payment-type.component.html',
  styleUrls: ['./payment-type.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class PaymentTypeComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterAccessNumberComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  private accessNumberName: string = "Access Number";  // default `Access Number`
  accessNumber: string = "";
  accessNumberMask: string = "AAAAAAAAAA";
  message: string = "";
  loginAttempts: number = 0;
  maxLoginAttempts: number = 0;
  public spanishSelected: boolean = false;
  public focusIntv: NodeJS.Timer | undefined = undefined;
  // keyboard
  keyboard: Keyboard | undefined = undefined;;

  keyboardNumberLayout: any = {
    "default": [
      "1",
      "2"
    ]
  };
  
  keyboardNumberLayoutSmall: any = {
    "default": [
      "1",
      "2"
    ]
  };
  
  kbShiftToggle: string = "";
  kbCapsLockOn: boolean = false;
  kbValue: string = "";
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  // subscriptions
  listener: keypress.Listener = new keypress.Listener();
  stationFault$: Subscription;

  constructor(
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private socketService: SocketService,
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
          if (this.debug) {
            this.logger.debug(`${this.logID}ngOnInit >> enter key pressed`);
          }
        },
      }, { // #1 key
        "keys": "1",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}ngOnInit >> #1 key pressed`);
          }
          this.router.navigate(["enter-access-number"]);
        },
      }, { // #2 key
        "keys": "2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}ngOnInit >> #2 key pressed`);
          }
          this.authService.login("999999")
          // set data
          this.authService.userLoggedIn = true;
          // emit event
          let data = {
            "access_number": "999999",
            "truck_number": this.authService.user.truckNumber,
          }
          this.socketService.sendEvent(Events.USER_1_LOGGED_IN, data);
          if (this.config?.enterSpare5ScreenUsed) {
            this.router.navigate(["enter-spare5"]);
          } else {
            this.router.navigate(["enter-volume"]);
          }
        },
      }
    ]);

    // set data
    this.spanishSelected = this.authService.spanishSelected;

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
      this.maxLoginAttempts = this.config?.maxLoginAttempts;

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // focus on input; use interval in case it is not loaded yet
      if (this.config?.keypadUsed) {
        this.focusIntv = setInterval(() => {
          // if (this.accessNumberChild) {
          //   this.accessNumberChild.focus();
          // }
        }, 500);
      } else {
        this.keyboard = new Keyboard({
          layout: this.config?.fiveInchScreenUsed ? this.keyboardNumberLayoutSmall : this.keyboardNumberLayout,
          onChange: (input: string) => this.onChange(input),
          onKeyPress: (button: string) => this.onKeyPress(button),
          maxLength: 10,
          disableButtonHold: true,
          display: {
            "{bksp}": `<img src="assets/material-symbols--backspace-outline.svg" alt="backspace" class="bksp">`,
          },
          theme: "hg-theme-default hg-layout-default myTheme",
          buttonTheme: [
            {
              class: "hg-red no-cursor",
              buttons: "0 1 2 3 4 5 6 7 8 9 {bksp}"
            },
          ]
        });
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 123 });
  }

  // keyboard

  private onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.kbValue = input;
  }

  private onKeyPress(button: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onKeyPress >> button pressed >> button = ${button}`);
    }
    console.log(button)
    // handle shift, caps lock, and shift reset
    if (button === "{shift}") {
      this.handleShift();
    } else if (button === "{lock}") {
      this.kbCapsLockOn = !this.kbCapsLockOn; // toggle caps lock
      this.handleShift();
    } else if (button == "1") {
      this.router.navigate(["enter-access-number"]);
    } else if (button == "2") {
      if (this.debug) {
        this.logger.debug(`${this.logID}ngOnInit >> #2 key pressed`);
      }
      this.authService.login("999999")
      // set data
      this.authService.userLoggedIn = true;
      // emit event
      let data = {
        "access_number": "999999",
        "truck_number": this.authService.user.truckNumber,
      }
      this.socketService.sendEvent(Events.USER_1_LOGGED_IN, data);
      this.router.navigate(["enter-volume"]);
    } else if (!this.kbCapsLockOn) {  // turn off shift layout if the caps lock is not on
      if (this.kbShiftToggle === "shift") {
        this.handleShift();
      }
    } 
  }

  private handleShift() {
    if (this.keyboard) {
      let currentLayout = this.keyboard.options.layoutName;
      this.kbShiftToggle = currentLayout === "default" ? "shift" : "default";

      this.keyboard.setOptions({
        layoutName: this.kbShiftToggle
      });

    }
  }

  public back() {
    this.location.back();
  }

  public logout() {
    this.authService.logout(true, true);
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();

    if (this.keyboard) {
      this.keyboard.destroy();
    }
    this.stationFault$.unsubscribe();
  }
}
