import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent, NumericTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { SocketService, PortalogicService, AuthService } from "../../portalogic.service";

// Interfaces
import { Config } from "../../interfaces/config";
import { Events } from "../../enum/Events";
import { Fault } from "../../interfaces/websocket/fault";

// Icons
import { faArrowDown } from '@fortawesome/free-solid-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../../environments/environment";

@Component({
  selector: 'app-add-pickup',
  templateUrl: './add-pickup.component.html',
  styleUrls: ['./add-pickup.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class AddPickupComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "AddPickupComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  title: string = "ADD PICKUP";
  editPickup: boolean = false;
  address: string = "";
  city: string = "";
  volume: number = 0;
  unitName: string = "";
  allowReturn: boolean = false;
  listener: keypress.Listener = new keypress.Listener();
  // HTML inputs
  @ViewChild("addressChild", { static: false }) public addressChild!: MaskedTextBoxComponent;
  @ViewChild("cityChild", { static: false }) public cityChild!: MaskedTextBoxComponent;
  @ViewChild("volumeChild", { static: false }) public volumeChild!: NumericTextBoxComponent;
  // icons
  faArrowDown = faArrowDown;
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
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F4 key pressed`);

          // navigate
          this.router.navigate(["confirm-pickups"]);
        },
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
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // allow return to confirm pickups screen
      if (this.authService.user.manifestPickups.length) {
        this.allowReturn = true;
      }

      // set user data
      if (this.debug) {
        this.logger.debug(`${this.logID}ngOnInit >> pickupAddress = ${this.authService.user.pickupAddress}; pickupCity = ${this.authService.user.pickupCity}; pickupVolume = ${this.authService.user.pickupVolume}; editPickup = ${this.authService.user.editPickup}`);
      }
      this.editPickup = this.authService.user.editPickup;
      if (this.editPickup) {
        this.title = "EDIT PICKUP";
      }
      this.addressChild.writeValue(this.authService.user.pickupAddress);
      this.cityChild.writeValue(this.authService.user.pickupCity);
      this.volumeChild.writeValue(this.authService.user.pickupVolume);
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 108 });
  }

  public submit() {
    try {
      // get data
      const address = this.addressChild.value;
      const city = this.cityChild.value;
      const volume = this.volumeChild.value;
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> address = ${address}; city = ${city}; volume = ${volume}`);
      }

      // validate
      if (!address) {
        this.notificationService.show({
          content: "Please enter an address.",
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
      } else if (!city) {
        this.notificationService.show({
          content: "Please enter a city.",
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
      } else if (!volume) {
        this.notificationService.show({
          content: "Please enter a volume.",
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

      // insert pickup
      if (this.editPickup) {
        // get update index
        const idx = this.authService.user.editPickupIdx;

        // update manifest pickup
        this.authService.user.manifestPickups[idx].Address = address;
        this.authService.user.manifestPickups[idx].City = city;
        this.authService.user.manifestPickups[idx].Volume = volume;
      } else {
        this.authService.user.manifestPickups.push({
          "ManifestNumber": this.authService.user.manifestNumber,
          "TruckNumber": this.authService.user.truckNumber,
          "initials": "",
          "WasteGeneratorID": 0,
          // DataValue
          "Volume": volume,
          "Address": address,
          "PhoneNumber": "",
          "City": city,
          "State": this.config?.DefaultState ?? "",
          "Zip": "",
          "WasteGeneratorName": "",
          "ProductType": this.authService.user.productTypeID,
          "non_wgn": true,
        });
      }

      // navigate
      this.router.navigate(["confirm-pickups"]);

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


  // focus

  addressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "ADDRESS",
      userField: "pickupAddress",
      userFieldType: "string",
      kbMaxLength: 30,
      returnRoute: "add-pickup",
      currentValue: this.addressChild.value,
    }

    // navigate
    this.router.navigate(["field-entry"]);
  }

  cityFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "CITY",
      userField: "pickupCity",
      userFieldType: "string",
      kbMaxLength: 30,
      returnRoute: "add-pickup",
      currentValue: this.cityChild.value,
    }

    // navigate
    this.router.navigate(["field-entry"]);
  }

  volumeFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "VOLUME",
      userField: "pickupVolume",
      userFieldType: "number",
      kbMaxLength: 5,
      returnRoute: "add-pickup",
      currentValue: this.volumeChild.value ? this.volumeChild.value.toString() : "",
    }

    // navigate
    this.router.navigate(["field-entry"]);
  }

  // other

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
