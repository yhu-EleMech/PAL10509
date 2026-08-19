import { Component, OnInit, AfterViewInit, OnDestroy, ViewEncapsulation, ViewChild } from '@angular/core';
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { DropDownListComponent } from '@progress/kendo-angular-dropdowns';

// Services
import { PortalogicService, AuthService, SocketService } from "../portalogic.service";

// Interfaces
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";
import { ProductType } from "../interfaces/ProductType";
import { StationTypes } from "../enum/StationTypes";
import { ProductTypeReceivedIntf } from "../interfaces/websocket/ProductTypeReceivedIntf";

// icons
import {
  faArrowLeft,
  faSignOut,
  faTemperatureFrigid,
  faThermometerHalf,
  faThermometerFull,
} from '@fortawesome/pro-regular-svg-icons';
import {
  faArrowUp,
  faArrowDown,
} from '@fortawesome/free-solid-svg-icons';

// Other
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { NGXLogger } from 'ngx-logger';
import { environment } from "../../environments/environment";

@Component({
  selector: 'app-product-type',
  templateUrl: './product-type.component.html',
  styleUrls: ['./product-type.component.scss'],
  encapsulation: ViewEncapsulation.None,
})
export class ProductTypeComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "ProductTypeComponent.";
  private debug: boolean = !environment.production;
  public config: Config | undefined = undefined;
  public staticProductTypesUsed: boolean = false;
  ProductTypeID: number = 0;
  productTypeData: Array<{ Description: string, ProductTypeID: number, SubProductTypeID: number }> = [];
  productTypeDefaultItem: { Description: string, ProductTypeID: number } = { Description: "Select type...", ProductTypeID: 0 };
  listener: keypress.Listener = new keypress.Listener();
  @ViewChild("productTypeChild", { static: false }) public productTypeChild!: DropDownListComponent;
  public spanishSelected: boolean = false;
  public editingValue: boolean = false;
  public stationID: number = 0;
  // icons
  faArrowLeft = faArrowLeft;
  faSignOut = faSignOut;
  faTemperatureFrigid = faTemperatureFrigid;
  faThermometerHalf = faThermometerHalf;
  faThermometerFull = faThermometerFull;
  faArrowUp = faArrowUp;
  faArrowDown = faArrowDown;
  // subscriptions
  stationFault$: Subscription;

  constructor(
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private notificationService: NotificationService,
    private socketService: SocketService,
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

          if (this.productTypeData.length) {
            this.productTypeChild.writeValue(this.productTypeData[0]);
          }
        },
      }, { // F4 key (down arrow)
        "keys": "f4",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F4 key pressed`);

          // validate
          if (!this.productTypeData.length) {
            this.logger.warn(`${this.logID}productTypeData has no length`);
            return;
          }

          // get values
          const productType = this.productTypeChild.value;
          let productTypeIndex = this.productTypeData.findIndex(obj => obj.ProductTypeID == productType.ProductTypeID);
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> productType = ${JSON.stringify(productType)}; productTypeIndex = ${productTypeIndex}`);
          }

          // select next entry
          if (productTypeIndex != (this.productTypeData.length - 1)) {
            productTypeIndex++;
            this.productTypeChild.writeValue(this.productTypeData[productTypeIndex]);
          }
        },
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": () => {
          this.logger.info(`${this.logID}constructor >> F5 key pressed`);

          // validate
          if (!this.productTypeData.length) {
            this.logger.warn(`${this.logID}constructor >> productTypeData has no length`);
            return;
          }

          // get values
          const productType = this.productTypeChild.value;
          let productTypeIndex = this.productTypeData.findIndex(obj => obj.ProductTypeID == productType.ProductTypeID);
          if (this.debug) {
            this.logger.debug(`${this.logID}constructor >> productType = ${JSON.stringify(productType)}; productTypeIndex = ${productTypeIndex}`);
          }

          // select previous entry
          if (productTypeIndex > 0) {
            productTypeIndex--;
            this.productTypeChild.writeValue(this.productTypeData[productTypeIndex]);
          }
        },
      }, { // enter key
        "keys": "enter",
        "prevent_default": true,
        "prevent_repeat": true,
        "on_keyup": async () => {
          this.logger.info(`${this.logID}constructor >> enter key pressed`);

          const productType = this.productTypeChild.value;

          this.submit(productType);
        },
      }
    ]);

    // set data
    this.spanishSelected = this.authService.spanishSelected;
    // this.spanishSelected = true;  // testing
    this.editingValue = this.authService.editingValue;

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

      // set data
      this.stationID = this.config?.StationID;
      // this.stationID = 4; // testing

      if (this.config?.designerTesting) {
        await this.authService.designerTestingLogin();
      }

      // get product types
      if (this.config?.designerTesting) {
        this.productTypeData = [{
          Description: "Septage",
          ProductTypeID: 1,
          SubProductTypeID: 1,
        }, {
          Description: "FOG",
          ProductTypeID: 2,
          SubProductTypeID: 2,
        }, {
          Description: "DAF",
          ProductTypeID: 3,
          SubProductTypeID: 3,
        }];
        if (this.config?.keypadUsed) {
          setTimeout(() => {
            this.productTypeChild.writeValue(this.productTypeData[0]);
          }, 1000);
        }
      } else {
        let productTypes: Array<ProductType> = [];
        if (this.config?.allowedProductTypesUsed) {
          productTypes = await this.portalogicService.getAllowedProductTypes(this.authService.user.accessNumber);
        } else {
          productTypes = await this.portalogicService.getProductTypes();
        }

        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> productTypes = ${JSON.stringify(productTypes)}`);
        }

        // set data
        for (const productType of productTypes) {
          if (this.config?.restrictedSubTypeUsed) {
            if (productType.SubType == this.config?.restrictedSubType) {
              this.productTypeData.push({
                Description: productType.Description,
                ProductTypeID: productType.ProductTypeID,
                SubProductTypeID: productType.SubType,
              });
            }
          } else {
            this.productTypeData.push({
              Description: productType.Description,
              ProductTypeID: productType.ProductTypeID,
              SubProductTypeID: productType.SubType,
            });
          }
        }
        if (this.debug) {
          this.logger.debug(`${this.logID}ngOnInit >> productTypeData = ${JSON.stringify(this.productTypeData)}`);
        }

        // set default item to first element
        if (this.config?.keypadUsed && this.productTypeData.length) {
          this.productTypeChild.writeValue(this.productTypeData[0]);

          // open/close first dropdown to get DOM to update
          this.productTypeChild.toggle();
          this.productTypeChild.toggle();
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
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 105 });
  }

  // other

  public productTypeOneClick() {
    this.submit(this.productTypeData[0]);
  }

  public productTypeTwoClick() {
    this.submit(this.productTypeData[1]);
  }

  public productTypeThreeClick() {
    this.submit(this.productTypeData[2]);
  }

  public back() {
    this.location.back();
  }

  public async submit(productType: any) {
    try {
      if (!productType) { // prevent errors in log
        return;
      }

      // get data
      const productTypeID = productType.ProductTypeID;
      const subProductTypeID = productType.SubProductTypeID;

      // validate data
      if (!productTypeID) {
        this.notificationService.show({
          content: "Please select a product.",
          cssClass: `hiddenNotification ${
            this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
          }`,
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
      if (this.debug) {
        this.logger.debug(`${this.logID}submit >> productTypeID = ${productTypeID}`);
      }

      // set data
      this.authService.user.productTypeID = productTypeID;
      this.authService.user.subProductTypeID = subProductTypeID;

      // log data
      this.logger.info(`${this.logID}submit >> product type selected >> product type = ${JSON.stringify(productType)}`);

      // navigate
      if (this.editingValue && this.config?.confirmScreenUsed) {
        this.router.navigate(["confirm"]);
      } else if (this.config?.enterWgPickupScreenUsed) {
        this.router.navigate(["add-wg-pickup"]);
      } else if (this.config?.enterPickupScreenUsed) {
        this.router.navigate(["add-pickup"]);
      } else if (this.config?.enterVolumeScreenUsed) {
        this.router.navigate(["enter-volume"]);
      } else if (this.config?.enterSpare1ScreenUsed) {
        this.router.navigate(["enter-spare1"]);
      } else if (this.config?.confirmScreenUsed) {
        this.router.navigate(["confirm"]);
      } else {
        if (this.config?.StationType == StationTypes.SCALE) {
          // tell station
          const data: ProductTypeReceivedIntf = {
            "product_type": productTypeID,
            "product_type_sub_type": subProductTypeID,
          };
          this.socketService.sendEvent(Events.PRODUCT_TYPE_RECEIVED, data);
          this.socketService.sendEvent(Events.GET_SCALE_WEIGHT);

          this.router.navigate(["please-wait", 0]);
        } else {
          this.router.navigate(["dispensing"]);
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

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
    this.stationFault$.unsubscribe();
  }

}
