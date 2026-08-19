import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";

// keyboard
import Keyboard from "simple-keyboard";

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";
import configFile from 'src/assets/config.json';

@Component({
  selector: 'app-enter-spare4',
  templateUrl: './enter-spare4.component.html',
  styleUrls: ['./enter-spare4.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class EnterSpare4Component implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "EnterSpare4Component.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  public configFile = configFile;
  spare4: string = "";
  spare4Mask: string = "00000000";
  @ViewChild("spare4Child", { static: false }) public spare4Child!: MaskedTextBoxComponent;
  listener: keypress.Listener = new keypress.Listener();
  public focusIntv: NodeJS.Timer | undefined = undefined;
  private allowSubmit: boolean = false;
  // keyboard
  keyboard: Keyboard | undefined = undefined;;
  keyboardTextLayout: any = {
    "default": [
      "1 2 3",
      "4 5 6",
      "7 8 9",
      "0 {bksp}",
    ]
  };
  kbShiftToggle: string = "";
  kbCapsLockOn: boolean = false;
  kbValue: string = "";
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
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F3 key pressed`);

          this.spare4Child.writeValue("");
          this.kbValue = "";
          if (this.keyboard) {

          }

          if (this.keyboard) {
            this.keyboard.setInput("");
          }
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

      // create keyboard
      if (this.config?.tenInchScreenUsed) {
        setTimeout(() => {
          // create keyboard
          this.keyboard = new Keyboard({
            layout: this.keyboardTextLayout,
            onChange: (input: string) => this.onChange(input),
            maxLength: 25,
            disableButtonHold: true,
          });
        });
      }

      // focus on input
      this.focusIntv = setInterval(() => {
        if (this.spare4Child) {
          this.spare4Child.focus();
        }
      }, 500);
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 137 });
  }

  public submit() {
    try {
      // check allow (prevent too fast screen changing)
      if (!this.allowSubmit) {
        if (this.debug) {
          this.logger.error(`${this.logID}submit >> submit not allowed yet`);
        }
        return;
      }

      // get data
      const spare4: number = Number(this.spare4Child.value);
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> spare4 = ${spare4}`);
      }

      // validate
      if (!spare4) {
        this.notificationService.show({
          content: "Please enter a value.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 2000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
        return;
      } else if (spare4 > 99998888) { // account for strange issues with too high numbers
        this.notificationService.show({
          content: "Value is too high.  Use a lower number.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 2000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
        return;
      }

      // set data
      this.authService.user.spare4 = spare4;

      // navigate
      if (this.config?.confirmScreenUsed) {
        this.router.navigate(["confirm"]);
      } else {
        this.logger.warn(`${this.logID}submit >> case unhandled`);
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

  // keyboard

  private onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.kbValue = input;
  }

  // other

  public spare4Focus() {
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
