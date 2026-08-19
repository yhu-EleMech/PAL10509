import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent } from '@progress/kendo-angular-inputs';

// Services
import { SocketService, PortalogicService, AuthService } from "../../portalogic.service";

// Interfaces
import { Config } from "../../interfaces/config";
import { Events } from "../../enum/Events";
import { Fault } from "../../interfaces/websocket/fault";
import { ManifestPickupIntf } from "../../interfaces/ManifestPickupIntf";
import { ProductType } from "../../interfaces/ProductType";

// Icons
import { faTrash, faEdit } from '@fortawesome/free-solid-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../../environments/environment";
import * as Chance from 'chance';

@Component({
  selector: 'app-confirm-pickups',
  templateUrl: './confirm-pickups.component.html',
  styleUrls: ['./confirm-pickups.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class ConfirmPickupsComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "ConfirmPickupsComponent.";
  private debug: boolean = !environment.production;
  submitInProgress: boolean = false;
  public config: Config | undefined = undefined;
  manifestPickups!: Array<ManifestPickupIntf>;
  manifestPickupsTotal: number = 0;
  listener: keypress.Listener = new keypress.Listener();
  // Icons
  faTrash = faTrash;
  faEdit = faEdit;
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
        "on_keyup": () => {
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> start key pressed`);
          }

          this.addPickup();
        },
      }, { // F2 key (Stop)
        "keys": "f2",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F2 key pressed`);

          if (this.submitInProgress) {
            this.logger.info(`${this.logID}constructor >> submit in progress >> do nothing`);
            return;
          }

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

      // set data
      this.manifestPickups = this.authService.user.manifestPickups;
      this.manifestPickupsTotal = this.calculateManifestPickupsTotal();
      //this.manifestPickups[0].WasteGeneratorName = "0123456789012345678901234567890123456789";  // testing a long name
      //this.manifestPickups[0].WasteGeneratorName = "One Two Three Four Five Six Seven Eight Nine Ten";  // testing a long name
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 110 });
  }

  async submit() {
    try {
      // validate
      if (this.submitInProgress) {
        this.logger.info(`${this.logID}submit >> submit in progress >> do nothing`);
        return;
      } else if (!this.manifestPickups.length) {
        this.notificationService.show({
          content: "Please add at least one pickup.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 3000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
        return;
      } else if (this.authService.user.debitAccount) {
        if (this.manifestPickupsTotal > this.authService.user.capacityBalance) {
          this.notificationService.show({
            content: `Total is higher than your balance by ${this.manifestPickupsTotal - this.authService.user.capacityBalance}.`,
            cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },
            type: { style: "warning", icon: false },  // none, success, error, warning, info
            hideAfter: 3000,  // milliseconds
            animation: {
              type: "slide",
              duration: 150, // milliseconds (notif)
            },
          });
          return;
        }
      }

      this.submitInProgress = true;

      // get array of unique product types used within the pickups
      let mixedLoad: boolean = false; // more than one type of product type used
      const productTypeIDArr: Array<number> = [];
      for (const pickup of this.manifestPickups) {
        productTypeIDArr.push(pickup.ProductType);
      }
      const uniqueProductTypes = [...new Set(productTypeIDArr)];
      if (uniqueProductTypes.length > 1) {
        mixedLoad = true;
      }
      if (this.debug) {
        this.logger.debug(`${this.logID}.submit >> productTypeIDArr = ${JSON.stringify(productTypeIDArr)}; uniqueProductTypes = ${JSON.stringify(uniqueProductTypes)}; mixedLoad = ${mixedLoad}`);
      }

      // get all product types
      const productTypes: Array<ProductType> = await this.portalogicService.getProductTypes();

      // find most expensive product type within the pickups
      let manifestProductTypeID: number = 0, productTypeSubType: number = 0, manifestCostPerUnit: number = 0;
      /// iterate over all product types
      for (const productType of productTypes) {
        // check if this product type is used in one of the pickup's product types
        if (uniqueProductTypes.includes(productType.ProductTypeID)) {
          // check if this product type has a higher cost than the current winner
          if (productType.CostPerUnit > manifestCostPerUnit) {
            // set highest winner
            manifestCostPerUnit = productType.CostPerUnit
            manifestProductTypeID = productType.ProductTypeID;
            productTypeSubType = productType.SubType;
          }
        }
      }

      // set user data
      this.authService.user.productTypeID = manifestProductTypeID;
      this.authService.user.subProductTypeID = productTypeSubType;

      // handle mixed load
      if (mixedLoad) {
        manifestProductTypeID = 0;
      }
      if (this.debug) {
        this.logger.debug(`${this.logID}.submit >> manifestProductTypeID = ${manifestProductTypeID}; manifestCostPerUnit = ${manifestCostPerUnit}`);
      }

      // call updatefog
      await this.portalogicService.submitFog(this.authService.user.truckNumber, this.manifestPickups, this.manifestPickupsTotal, manifestProductTypeID, manifestCostPerUnit);

      // navigate
      this.router.navigate(["dispensing"]);

      this.submitInProgress = false;
    } catch (error: any) {
      this.submitInProgress = false;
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

  // buttons

  editPickup(manifestPickup: ManifestPickupIntf, idx: number) {
    if (this.config?.enterPickupScreenUsed) {
      // set data
      this.authService.user.pickupAddress = manifestPickup.Address;
      this.authService.user.pickupCity = manifestPickup.City;
      this.authService.user.pickupVolume = manifestPickup.Volume;
      this.authService.user.editPickup = true;
      this.authService.user.editPickupIdx = idx;

      // navigate
      this.router.navigate(["add-pickup"]);
    } else if (this.config?.enterWgPickupScreenUsed) {
      // navigate
      this.router.navigate(["add-wg-pickup", manifestPickup.WasteGeneratorID]);
    } else {
      this.logger.error(`${this.logID}editPickup >> case unhandled`);
    }
  }

  deletePickup(manifestPickup: ManifestPickupIntf) {
    const index: number = this.manifestPickups.indexOf(manifestPickup);

    if (index !== -1) {
      this.manifestPickups.splice(index, 1);
      this.manifestPickupsTotal = this.calculateManifestPickupsTotal();
    }
  }

  addPickup() {
    // validate
    if (this.submitInProgress) {
      this.logger.info(`${this.logID}addPickup >> submit in progress >> do nothing`);
      return;
    } else if (this.config) {
      if (this.manifestPickups.length >= this.config.MaxPickups) {
        this.notificationService.show({
          content: `Maximum number of pickups reached (${this.config?.MaxPickups}).`,
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 3000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
        return;
      }
    }

    if (this.config?.enterPickupScreenUsed) {
      // clear previous entry
      this.authService.user.pickupAddress = "";
      this.authService.user.pickupCity = "";
      this.authService.user.pickupVolume = 0;
      this.authService.user.editPickup = false;

      // navigate
      this.router.navigate(["add-pickup"]);
    } else if (this.config?.enterWgPickupScreenUsed) {
      // navigate
      this.router.navigate(["add-wg-pickup"]);
    } else {
      this.logger.error(`${this.logID}addPickup >> case unhandled`);
    }
  }

  // other

  calculateManifestPickupsTotal(): number {
    return this.manifestPickups.reduce((n, { Volume }) => n + Volume, 0);
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
