import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";

// icons
import {
  faArrowLeft,
  faCheck,
  faSignOut,
} from '@fortawesome/pro-regular-svg-icons';

// keyboard
import Keyboard from "simple-keyboard";
// import layout from "simple-keyboard-layouts/build/layouts/spanish";

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-enter-spare14',
  templateUrl: './enter-spare14.component.html',
  styleUrls: ['./enter-spare14.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterSpare14Component implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterSpare14Component.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  @ViewChild("Spare14Child", { static: false }) public Spare14Child!: MaskedTextBoxComponent;
  public focusIntv: NodeJS.Timer | undefined = undefined;
  listener: keypress.Listener = new keypress.Listener();
  public spanishSelected: boolean = false;
  public editingValue: boolean = false;
  private allowSubmit: boolean = false;
  // keyboard
  keyboard: Keyboard | undefined = undefined;;
  keyboardTextLayout: any = {
    "default": [
      "1 2 3 4 5 6 7 8 9 0 - {bksp}",
      "Q W E R T Y U I O P",
      "A S D F G H J K L ;",
      "Z X C V B N M , .",
      "{space}"
    ],
  };
  kbShiftToggle: string = "";
  kbCapsLockOn: boolean = false;
  kbValue: string = "";
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  // subscriptions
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

          this.Spare14Child.writeValue("");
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

          this.submit();
        },
      }
    ]);

    // set data
    this.spanishSelected = this.authService.spanishSelected;
    // this.spanishSelected = true;  // testing
    this.editingValue = this.authService.editingValue;
    this.kbValue = this.authService.user.spare14;

    // subscribe to websockets
    this.stationFault$ = this.socketService.stationFault.subscribe((event: Fault) => {
      if (event.stationFault) {
        this.logger.warn(`${this.logID}constructor >> station fault; fault = ${JSON.stringify(event.fault)}`);

        this.router.navigate(["fault", event.fault]);
      }
    });

    // allow screen to advanced
    setTimeout(() => {
      this.allowSubmit = true;
    }, 700);
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // listen for keys
      if (!this.config?.keypadUsed) {
        setTimeout(() => {
          // create keyboard
          this.keyboard = new Keyboard({
            layout: this.keyboardTextLayout,
            onChange: (input: string) => this.onChange(input),
            maxLength: 25,
            disableButtonHold: true,
            display: {
              "{bksp}": this.spanishSelected ? "retroceso" : "backspace",
              "{space}": this.spanishSelected ? "espacio" : "space",
            },
          });

          // set value
          if (this.kbValue) {
            this.keyboard.setInput(this.kbValue);
          }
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

    // focus on input
    if (this.config?.keypadUsed) {
      this.focusIntv = setInterval(() => {
        if (this.Spare14Child) {
          this.Spare14Child.focus();
        }
      }, 500);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 133 });
  }

  // keyboard

  private onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.kbValue = input;
  }

  // other

  public back() {
    this.location.back();
  }

  public async submit() {
    try {
      // check allow (prevent too fast screen changing)
      if (!this.allowSubmit) {
        if (this.debug) {
          this.logger.error(`${this.logID}submit >> submit not allowed yet`);
        }
        return;
      }

      // get
      const spare14: string = this.Spare14Child.value;

      // log data
      this.logger.info(`${this.logID}submit >> spare14 = ${spare14}`);

      // set data
      this.authService.user.spare14 = spare14;

      // navigate
      if (this.editingValue && this.config?.confirmScreenUsed) {
        this.router.navigate(["confirm"]);
      } else if (this.config?.selectProductTypeScreenUsed) {
        this.router.navigate(["product-type"]);
      } else {
        this.router.navigate(["dispensing"]);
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

  public spare14focus() {
    if (this.focusIntv) {
      clearInterval(this.focusIntv);
    }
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
