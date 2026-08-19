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
import { UserField } from "../interfaces/UserField";

// icons
import {
  faArrowLeft,
  faCheck,
  faSignOut,
} from '@fortawesome/pro-regular-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import Keyboard from "simple-keyboard";
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-field-entry',
  templateUrl: './field-entry.component.html',
  styleUrls: ['./field-entry.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class FieldEntryComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "FieldEntryComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  public userFieldTitle: string = "";
  userField!: typeof UserField;
  userFieldType: string = "";
  returnRoute: string = "";
  kbValue: string = "";
  listener: keypress.Listener = new keypress.Listener();
  public focusIntv: NodeJS.Timer | undefined = undefined;
  @ViewChild("kbValueChild", { static: false }) public kbValueChild!: MaskedTextBoxComponent;
  // icons
  faArrowLeft = faArrowLeft;
  faCheck = faCheck;
  faSignOut = faSignOut;
  // keyboard
  keyboard: Keyboard | undefined = undefined;;
  keyboardTextLayout: any = {
    "default": [
      "1 2 3 4 5 6 7 8 9 0 - {bksp}",
      "q w e r t y u i o p",
      "a s d f g h j k l ; {lock}",
      "z x c v b n m , . {shift}",
      "{space}"
    ],
    "shift": [
      "! @ # $ % ^ & * ( ) _ {bksp}",
      "Q W E R T Y U I O P",
      "A S D F G H J K L : {lock}",
      "Z X C V B N M < > {shift}",
      "{space}"
    ]
  };
  keyboardNumberLayout: any = {
    "default": [
      "1 2 3",
      "4 5 6",
      "7 8 9",
      "0 {bksp}",
    ]
  };
  keyboardNumberLayoutSmall: any = {
    "default": [
      "1 2 3 4 5",
      "6 7 8 9 0",
      "{bksp}",
    ]
  };
  keyboardIpAddressLayout: any = {
    "default": [
      "1 2 3 4 5",
      "6 7 8 9 0",
      ". {bksp}",
    ]
  };
  keyboardMacAddressLayout: any = {
    "default": [
      "1 2 3 4 5 6 7 8 9 0",
      "a b c d e f g",
      ": {bksp}",
    ]
  };
  kbMaxLength: number = 0;
  kbShiftToggle: string = "";
  kbCapsLockOn: boolean = false;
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

          this.router.navigate([this.returnRoute]);
        },
      }, { // F3 key (Clear/Pause)
        "keys": "f3",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F3 key pressed`);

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

        if (this.portalogicService.fieldEntryData.userField != "adminCode") {
          this.router.navigate(["fault", event.fault]);
        }
      }
    });

    // focus on input
    this.focusIntv = setInterval(() => {
      if (this.kbValueChild) {
        this.kbValueChild.focus();
      }
    }, 500);
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      // get data
      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
        if (this.portalogicService.fieldEntryData) {
          if (this.debug) {
            this.logger.debug(`${this.logID}ngOnInit >> fieldEntryData = ${JSON.stringify(this.portalogicService.fieldEntryData)}`);
          }

          this.userFieldTitle = this.portalogicService.fieldEntryData.userFieldTitle;
          this.userField = this.portalogicService.fieldEntryData.userField;
          this.userFieldType = this.portalogicService.fieldEntryData.userFieldType;
          this.kbMaxLength = this.portalogicService.fieldEntryData.kbMaxLength;
          this.returnRoute = this.portalogicService.fieldEntryData.returnRoute;
          this.kbValue = this.portalogicService.fieldEntryData.currentValue;
        } else {
          this.userFieldTitle = "LAN 1 MAC ADDRESS";
          this.userField = "eth0Mac";
          this.userFieldType = "macAddress";
          this.kbMaxLength = 17;
          this.returnRoute = "network";
        }
      } else {
        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> fieldEntryData = ${JSON.stringify(this.portalogicService.fieldEntryData)}`);
        }

        this.userFieldTitle = this.portalogicService.fieldEntryData.userFieldTitle;
        this.userField = this.portalogicService.fieldEntryData.userField;
        this.userFieldType = this.portalogicService.fieldEntryData.userFieldType;
        this.kbMaxLength = this.portalogicService.fieldEntryData.kbMaxLength;
        this.returnRoute = this.portalogicService.fieldEntryData.returnRoute;
        this.kbValue = this.portalogicService.fieldEntryData.currentValue;
      }

      // create keyboard
      switch (this.userFieldType) {
        case "string": {
          setTimeout(() => {
            this.keyboard = new Keyboard({
              layout: this.keyboardTextLayout,
              onChange: (input: string) => this.onChange(input),
              onKeyPress: (button: string) => this.onKeyPress(button),
              display: {
                "{bksp}": "<-",
              },
              maxLength: this.kbMaxLength,
              disableButtonHold: true,
            });

            // update keyboard value (if editing a field with data already)
            if (this.kbValue) {
              this.keyboard.setInput(this.kbValue);
            }
          });
          break;
        }
        case "number": {
          setTimeout(() => {
            this.keyboard = new Keyboard({
              layout: this.config?.tenInchScreenUsed ? this.keyboardNumberLayout : this.keyboardNumberLayoutSmall,
              onChange: (input: string) => this.onChange(input),
              onKeyPress: (button: string) => this.onKeyPress(button),
              display: {
                "{bksp}": "<-",
              },
              maxLength: this.kbMaxLength,
              disableButtonHold: true,
            });

            // update keyboard value (if editing a field with data already)
            if (this.kbValue) {
              this.keyboard.setInput(this.kbValue);
            }
          });
          break;
        }
        case "ipAddress": {
          setTimeout(() => {
            this.keyboard = new Keyboard({
              layout: this.keyboardIpAddressLayout,
              onChange: (input: string) => this.onChange(input),
              onKeyPress: (button: string) => this.onKeyPress(button),
              display: {
                "{bksp}": "<-",
              },
              maxLength: this.kbMaxLength,
              disableButtonHold: true,
            });

            // update keyboard value (if editing a field with data already)
            if (this.kbValue) {
              this.keyboard.setInput(this.kbValue);
            }
          });
          break;
        }
        case "macAddress": {
          setTimeout(() => {
            this.keyboard = new Keyboard({
              layout: this.keyboardMacAddressLayout,
              onChange: (input: string) => this.onChange(input),
              onKeyPress: (button: string) => this.onKeyPress(button),
              display: {
                "{bksp}": "<-",
              },
              maxLength: this.kbMaxLength,
              disableButtonHold: true,
            });

            // update keyboard value (if editing a field with data already)
            if (this.kbValue) {
              this.keyboard.setInput(this.kbValue);
            }
          });
          break;
        }
        default: {
          this.logger.error(`${this.logID}ngOnInit >> userFieldType unhandled >> userFieldType = ${this.userFieldType}`);
          break;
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

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 128 });
  }

  // keyboard

  onChange(input: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onChange >> input changed >> input = ${input}`);
    }

    this.kbValue = input;
  }

  onKeyPress(button: string) {
    if (this.debug) {
      this.logger.debug(`${this.logID}onKeyPress >> button pressed >> button = ${button}`);
    }

    // handle shift, caps lock, and shift reset
    if (button === "{shift}") {
      this.handleShift();
    } else if (button === "{lock}") {
      this.kbCapsLockOn = !this.kbCapsLockOn; // toggle caps lock
      this.handleShift();
    } else if (!this.kbCapsLockOn) {  // turn off shift layout if the caps lock is not on
      if (this.kbShiftToggle === "shift") {
        this.handleShift();
      }
    }
  }

  onInputChange(event: any) {
    if (this.keyboard) {
      this.keyboard.setInput(event.target.value);
    }
  }

  handleShift() {
    if (this.keyboard) {
      let currentLayout = this.keyboard.options.layoutName;
      this.kbShiftToggle = currentLayout === "default" ? "shift" : "default";

      this.keyboard.setOptions({
        layoutName: this.kbShiftToggle
      });
    }
  }

  // other

  public back() {
    this.location.back();
  }

  public async submit() {
    try {
      let userInput: string = "";
      if (this.kbValue) {
        userInput = this.kbValue;
      } else {
        userInput = this.kbValueChild.value;  // input was made with keypad instead of on screen keyboard
      }

      // set data
      switch (this.userField) {
        // add-pickup
        case "pickupAddress": {
          if (this.authService.user) {
            this.authService.user.pickupAddress = userInput;
          } else {
            this.logger.error(`${this.logID}submit >> user is null`)
          }
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "pickupCity": {
          if (this.authService.user) {
            this.authService.user.pickupCity = userInput;
          } else {
            this.logger.error(`${this.logID}submit >> user is null`)
          }
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "pickupVolume": {
          if (this.authService.user) {
            this.authService.user.pickupVolume = Number(this.kbValue);
          } else {
            this.logger.error(`${this.logID}submit >> user is null`)
          }
          this.router.navigate([this.returnRoute]);
          break;
        }
        // network - bridge
        case "bridgeMac1": {
          this.authService.networkEntries.bridgeMac1 = userInput;
          this.authService.networkEntriesDirty.bridgeMac1Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "bridgeMac2": {
          this.authService.networkEntries.bridgeMac2 = userInput;
          this.authService.networkEntriesDirty.bridgeMac2Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "bridgeGateway": {
          this.authService.networkEntries.bridgeGateway = userInput;
          this.authService.networkEntriesDirty.bridgeGatewayDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "bridgeNameserver1": {
          this.authService.networkEntries.bridgeNameserver1 = userInput;
          this.authService.networkEntriesDirty.bridgeNameserver1Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "bridgeNameserver2": {
          this.authService.networkEntries.bridgeNameserver2 = userInput;
          this.authService.networkEntriesDirty.bridgeNameserver2Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "bridgeIpAddress": {
          this.authService.networkEntries.bridgeIpAddress = userInput;
          this.authService.networkEntriesDirty.bridgeIpAddressDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        // network - general
        case "controllerIPaddress": {
          this.authService.networkEntries.controllerIPaddress = userInput;
          this.authService.networkEntriesDirty.controllerIPaddressDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "readerIPaddress": {
          this.authService.networkEntries.readerIPaddress = userInput;
          this.authService.networkEntriesDirty.readerIPaddressDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "ntpServer": {
          this.authService.networkEntries.ntpServer = userInput;
          this.authService.networkEntriesDirty.ntpServerDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        // network - eth0
        case "eth0Mac": {
          this.authService.networkEntries.eth0Mac = userInput;
          this.authService.networkEntriesDirty.eth0MacDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth0Gateway": {
          this.authService.networkEntries.eth0Gateway = userInput;
          this.authService.networkEntriesDirty.eth0GatewayDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth0Nameserver1": {
          this.authService.networkEntries.eth0Nameserver1 = userInput;
          this.authService.networkEntriesDirty.eth0Nameserver1Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth0Nameserver2": {
          this.authService.networkEntries.eth0Nameserver2 = userInput;
          this.authService.networkEntriesDirty.eth0Nameserver2Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth0IpAddress": {
          this.authService.networkEntries.eth0IpAddress = userInput;
          this.authService.networkEntriesDirty.eth0IpAddressDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        // network - eth1
        case "eth1Mac": {
          this.authService.networkEntries.eth1Mac = userInput;
          this.authService.networkEntriesDirty.eth1MacDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth1Gateway": {
          this.authService.networkEntries.eth1Gateway = userInput;
          this.authService.networkEntriesDirty.eth1GatewayDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth1Nameserver1": {
          this.authService.networkEntries.eth1Nameserver1 = userInput;
          this.authService.networkEntriesDirty.eth1Nameserver1Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth1Nameserver2": {
          this.authService.networkEntries.eth1Nameserver2 = userInput;
          this.authService.networkEntriesDirty.eth1Nameserver2Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "eth1IpAddress": {
          this.authService.networkEntries.eth1IpAddress = userInput;
          this.authService.networkEntriesDirty.eth1IpAddressDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        // network - wifi
        case "wifiGateway": {
          this.authService.networkEntries.wifiGateway = userInput;
          this.authService.networkEntriesDirty.wifiGatewayDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "wifiNameserver1": {
          this.authService.networkEntries.wifiNameserver1 = userInput;
          this.authService.networkEntriesDirty.wifiNameserver1Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "wifiNameserver2": {
          this.authService.networkEntries.wifiNameserver2 = userInput;
          this.authService.networkEntriesDirty.wifiNameserver2Dirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "wifiIpAddress": {
          this.authService.networkEntries.wifiIpAddress = userInput;
          this.authService.networkEntriesDirty.wifiIpAddressDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "wifiSSID": {
          this.authService.networkEntries.wifiSSID = userInput;
          this.authService.networkEntriesDirty.wifiSSIDDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        case "wifiSSIDpassword": {
          this.authService.networkEntries.wifiSSIDpassword = userInput;
          this.authService.networkEntriesDirty.wifiSSIDpasswordDirty = true;
          this.router.navigate([this.returnRoute]);
          break;
        }
        // other
        case "adminCode": {
          this.authService.adminLogin(parseInt(userInput));
          break;
        }
        default: {
          this.logger.error(`${this.logID}submit >> listener >> enter key >> userField case undhandled >> userField = ${this.userField}`);
          break;
        }
      }
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> userInput = ${userInput}; pickupAddress = ${this.authService.user.pickupAddress}; pickupCity = ${this.authService.user.pickupCity}; pickupVolume = ${this.authService.user.pickupVolume}`);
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

  public kbValueFocus() {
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
