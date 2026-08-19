// Angular
import { Injectable, Output, EventEmitter } from "@angular/core";
import { HttpClient, HttpHeaders } from "@angular/common/http";
import { Router } from "@angular/router";
import { Location } from '@angular/common';

// Progress
import { NotificationService } from "@progress/kendo-angular-notification";

// rxjs
import { firstValueFrom } from "rxjs";
import { webSocket, WebSocketSubject } from "rxjs/webSocket";
import { retry, RetryConfig, catchError } from "rxjs/operators";

// Interfaces
import { Events } from "./enum/Events";
import { Fault } from "./interfaces/websocket/fault";
import { FlowUpdate } from "./interfaces/websocket/flowUpdate";
import { CardScanned } from "./interfaces/websocket/cardScanned";
import { ScaleReadOKIntf } from "./interfaces/websocket/ScaleReadOKIntf";
import { Config } from "./interfaces/config";
import { User } from "./interfaces/User";
import { FieldEntryData } from "./interfaces/FieldEntryData";
import { eBoxNetworkIntf } from "./interfaces/eBoxNetworkIntf";
import { NetworkEntries } from "./interfaces/NetworkEntries";
import { NetworkEntriesDirty } from "./interfaces/NetworkEntriesDirty";
import { ValidateAccountIntf } from "./interfaces/ValidateAccountIntf";
import { ProductType } from "./interfaces/ProductType";
import { WasteGeneratorIntf } from "./interfaces/WasteGeneratorIntf";
import { ManifestPickupIntf } from "./interfaces/ManifestPickupIntf";
import { StationOrdersIntf } from "./interfaces/StationOrdersIntf";

// Other
import { environment } from "../environments/environment";
import { NGXLogger } from 'ngx-logger';
import * as Chance from 'chance';
import { DateTime } from "luxon";
import { IInactivityConfig, InactivityCountdownTimer } from 'inactivity-countdown-timer';

// Setup
export let SERVER: string = "";
if (environment.production) {
  SERVER = window.location.hostname;
} else {
  SERVER = "10.0.0.2";  // station 1
  //SERVER = "10.0.0.12";  // station 2
  // SERVER = "192.168.2.2";
}

/* #region */
/* #endregion */

/******************************** General ********************************/
/* #region */

@Injectable({
  providedIn: "root"
})
export class PortalogicService {
  private logID: string = "PortalogicService.";
  private debug: boolean = !environment.production;
  private BASE_URL: string = "";
  // transfer data
  fieldEntryData!: FieldEntryData;
  receiptChosen: boolean = false;
  fillPointOne: string = "VALVE 1";
  fillPointTwo: string = "VALVE 2";

  constructor(
    private http: HttpClient,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
  ) {
    this.BASE_URL = `http://${SERVER}:8080/`;
    this.logger.info(`${this.logID}constructor >> BASE_URL = ${this.BASE_URL}`);
  }

  private post(url: string, body: Object): Promise<any> {
    // create headers
    const httpOptions = {
      headers: new HttpHeaders({
        "Content-Type": "application/json",
      })
    };

    return firstValueFrom(this.http.post(this.BASE_URL + url, body, httpOptions));
  }

  private get(url: string): Promise<any> {
    const URL = this.BASE_URL + url;
    if (this.debug) {
      this.logger.debug(`${this.logID}get >> URL = ${URL}`);
    }

    return firstValueFrom(this.http.get(URL));
  }

  // app
  /* #region */
  public async getConfig(): Promise<Config> {
    try {
      // test: http://10.0.0.2:8080/get_startup_info
      return await this.get("get_startup_info");
    } catch (error: any) {
      this.logger.error(`${this.logID}getConfig >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getFillPoints(): Promise<any> {
    try {
      const configYaml = await this.get("get_config");
      this.fillPointOne = configYaml.screen.nozzle_type_string_1 ?? "VALVE 1";
      this.fillPointTwo = configYaml.screen.nozzle_type_string_2 ?? "VALVE 2";
    } catch (error: any) {
      this.logger.error(`${this.logID}getConfigYaml >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getWGN(): Promise<Array<WasteGeneratorIntf>> {
    try {
      // test: http://10.0.0.2:8080/get_wgn
      return await this.get("get_wgn");
    } catch (error: any) {
      this.logger.error(`${this.logID}getWGN >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getProductTypes(): Promise<Array<ProductType>> {
    try {
      // test: http://10.0.0.2:8080/get_product_types
      return await this.get("get_product_types");
    } catch (error: any) {
      this.logger.error(`${this.logID}getProductTypes >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getProductType(productTypeID: number): Promise<ProductType> {
    try {
      const data = {
        "product_type_id": productTypeID
      }
      return await this.post("getProductType", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}getProductTypes >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async checkOpenScaleRecords(accessCodeID: number): Promise<{ count: number }> {
    try {
      const data = {
        "access_code_id": accessCodeID
      }
      return await this.post("checkOpenScaleRecords", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}checkOpenScaleRecords >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async checkScaleOpenRecords(accessCodeID: number): Promise<{ count: number }> {
    try {
      const data = {
        "access_code_id": accessCodeID
      }
      return await this.post("checkScaleOpenRecords", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}checkScaleOpenRecords >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async submitFog(truckNumber: number, manifestPickups: Array<ManifestPickupIntf>, totalVolume: number, manifestProductTypeID: number, manifestCostPerUnit: number): Promise<void> {
    try {
      // create fog data
      const fogData = {
        "truck_number": truckNumber,
        "total_vol": totalVolume,
        "manifest_product_type_id": manifestProductTypeID, // most expensive product type ID within the pickups
        "manifest_cost_per_unit": manifestCostPerUnit, // most expensive product type cost per unit within the pickups
        "pickups": manifestPickups,
      };

      // log FOG data
      this.logger.info(`${this.logID}submitFOG >> fogData = ${JSON.stringify(fogData)}`);

      // format fog data for GET request
      // let fogDataStr: string = encodeURIComponent(JSON.stringify(fogData));
      // fogDataStr = fogDataStr.replace(/[^\x00-\x7F]/g, ''); // remove all non-ASCII characters

      // post data
      return await this.post("update_fog", fogData);
    } catch (error: any) {
      this.logger.error(`${this.logID}submitFog >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getAllowedProductTypes(accessNumber: string): Promise<Array<ProductType>> {
    try {

      const data = {
        "access_number": accessNumber
      }
      const url = "getProductTypes_byAccessCode";
      if (this.debug) {
        this.logger.debug(`${this.logID}getAllowedProductTypes >> url = ${url}`);
      }

      return await this.post(url, data);
    } catch (error: any) {
      this.logger.error(`${this.logID}getAllowedProductTypes >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getWgnByAllowedCustomers(truckNumber: number): Promise<Array<WasteGeneratorIntf>> {
    try {
      // test: <http://10.0.0.2:8080/get_product_types>

      const data = {
        "truck_number": truckNumber
      }
      return await this.post("get_wgn_by_allowed_customers", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}getWgnByAllowedCustomers >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async checkBlackList(accessCodeID: number): Promise<{ count: number }> {
    try {
      const data = {
        "access_code_id": accessCodeID
      }
      return await this.post("check_black_list", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}checkBlackList >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getLastOrder(): Promise<StationOrdersIntf> {
    try {
      // test: http://10.0.0.2:8080/get_last_order
      return await this.get("get_last_order");
    } catch (error: any) {
      this.logger.error(`${this.logID}getLastOrder >> error = ${error}`);
      throw new Error(error.toString());
    }
  }
  /* #endregion */

  // linux-kiosk-admin
  /* #region */
  public async runCommand(command: string): Promise<void> {
    try {
      return await this.get(command);
    } catch (error: any) {
      this.logger.error(`${this.logID}runCommand >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async sendEvent(seqEvent: number): Promise<void> {
    try {
      const data = {
        "seq_event": seqEvent
      }
      return await this.post("send_event", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}sendEvent >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getNetwork(): Promise<eBoxNetworkIntf> {
    try {
      return await this.get("get_interfaces1");
    } catch (error: any) {
      this.logger.error(`${this.logID}getNetwork >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async submitGeneral(data: any): Promise<void> {
    try {
      return await this.post("submitGeneral", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}submitGeneral >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async submitBridge(mac1: string, mac2: string, gateway: string, addresses: Array<string>, nameservers: Array<string>): Promise<void> {
    try {
      const data = {
        "mac1": mac1 ?? "",
        "mac2": mac2 ?? "",
        "gateway": gateway ?? "",
        "addresses": addresses ?? [],
        "nameservers": nameservers ?? [],
      };
      return await this.post("submitBridge", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}submitBridge >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async submitEth(port: 1 | 2, mac: string, gateway: string, addresses: Array<string>, nameservers: Array<string>, deleteEth: boolean): Promise<void> {
    try {
      const data = {
        "mac": mac ?? "",
        "gateway": gateway ?? "",
        "addresses": addresses ?? [],
        "nameservers": nameservers ?? [],
        "deleteEth": deleteEth,
      };
      return await this.post(`submitEth${port}`, data);
    } catch (error: any) {
      this.logger.error(`${this.logID}submitEth >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async submitWiFi(gateway: string, addresses: Array<string>, nameservers: Array<string>, deleteWiFi: boolean, ssid: string, ssidPassword: string): Promise<void> {
    try {
      const data = {
        "gateway": gateway,
        "addresses": addresses,
        "nameservers": nameservers,
        "deleteWiFi": deleteWiFi,
        "ssid": ssid,
        "ssidPassword": ssidPassword,
      };
      return await this.post("submitWiFi", data);
    } catch (error: any) {
      this.logger.error(`${this.logID}submitEth >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async getDateTime(): Promise<{ data: string }> {
    try {
      // test: http://10.0.0.2:8080/get_date_time
      return await this.get("get_date_time");
    } catch (error: any) {
      this.logger.error(`${this.logID}getDateTime >> error = ${error}`);
      throw new Error(error.toString());
    }
  }
  /* #endregion */

}

/* #endregion */
/******************************** Web Sockets ********************************/
/* #region */

@Injectable({
  providedIn: "root"
})
export class SocketService {
  private logID: string = "SocketService.";
  private debug: boolean = !environment.production;
  private config: Config | undefined = undefined;
  private BASE_URL: string = "";
  private retryConfig: RetryConfig = {
    delay: 3000,
  };
  public socket!: WebSocketSubject<any>;
  public event = Event;

  // event emitters
  @Output() wsClosed: EventEmitter<boolean> = new EventEmitter();
  @Output() wsError: EventEmitter<boolean> = new EventEmitter();
  @Output() stationClosed: EventEmitter<boolean> = new EventEmitter();
  @Output() stationFault: EventEmitter<Fault> = new EventEmitter();
  @Output() stationRecovered: EventEmitter<boolean> = new EventEmitter();
  @Output() flowUpdated: EventEmitter<FlowUpdate> = new EventEmitter();
  @Output() transComplete: EventEmitter<boolean> = new EventEmitter();
  @Output() fillPoint1Complete: EventEmitter<boolean> = new EventEmitter();
  @Output() fillPoint2Complete: EventEmitter<boolean> = new EventEmitter();
  @Output() cardScanned: EventEmitter<CardScanned> = new EventEmitter();
  @Output() scaleReadError: EventEmitter<boolean> = new EventEmitter();
  @Output() scaleReadOK: EventEmitter<ScaleReadOKIntf> = new EventEmitter();
  @Output() waterStopPressed: EventEmitter<null> = new EventEmitter();
  // end transaction without going to the fault screen
  @Output() noFLowLogOff: EventEmitter<boolean> = new EventEmitter();
  @Output() transTimeLimit: EventEmitter<boolean> = new EventEmitter();
  @Output() lowPh: EventEmitter<boolean> = new EventEmitter();
  @Output() highPh: EventEmitter<boolean> = new EventEmitter();
  @Output() ccTransAuthOK: EventEmitter<boolean> = new EventEmitter();
  @Output() ccTransAuthDecline: EventEmitter<boolean> = new EventEmitter();
  @Output() ccTransAuthorizing: EventEmitter<boolean> = new EventEmitter();
  @Output() confirmPurchase: EventEmitter<{ purchaseAmount: string }> = new EventEmitter();

  constructor(
    private notificationService: NotificationService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
    private portalogicService: PortalogicService,
  ) {
    this.BASE_URL = `ws://${SERVER}:8090/`;
    this.getConfig();
  }

  async getConfig() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();
    } catch (error: any) {
      this.logger.error(`${this.logID}getConfig >> error = ${error}`);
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

  public connect(): void {
    this.logger.info(`${this.logID}connect >> initialize websocket at ${this.BASE_URL}`);

    this.socket = webSocket({
      url: this.BASE_URL,
      openObserver: {
        next: () => {
          this.wsClosed.emit(false);
        }
      },
      closeObserver: {
        next: () => {
          this.wsClosed.emit(true);
        }
      },
    });
    this.socket.pipe(retry(this.retryConfig)).subscribe({
      next: (msg: any) => {  // Called whenever there is a message from the server
        if (this.debug && (msg.event != "flow_updated")) {
          this.logger.debug(`${this.logID}connect >> message received >> msg = ${JSON.stringify(msg)}`);
        }
        this.handleMessage(msg);
      },
      error: (err: any) => {
        this.logger.error(`${this.logID}connect >> websocket error; error = ${err}`);
        this.notificationService.show({
          content: "Websocket error.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
          type: { style: "error", icon: false },  // none, success, error, warning, info
          hideAfter: 2000,  // milliseconds
          animation: {
            type: "fade",
            duration: 150, // milliseconds (notif)
          },
        });
      },
      complete: () => { // called when connection is closed (for whatever reason)
        this.logger.error(`${this.logID}connect >> websocket connection closed`);
      }
    });
  }

  private handleMessage(msg: any) {
    const event = msg.event;
    if (this.debug) {
      this.logger.debug(`${this.logID}handleMessage >> message = ${JSON.stringify(msg)}`);
    }

    switch (event) {
      case Events.STATION_CLOSED: {
        this.stationClosed.emit(true);
        break;
      }
      case Events.STATION_OPEN: {
        this.stationClosed.emit(false);
        break;
      }
      case Events.STATION_FAULT: {
        this.stationFault.emit({
          stationFault: true,
          fault: msg.data
        });
        break;
      }
      case Events.STATION_FAULT_CLEARED: {
        this.stationFault.emit({
          stationFault: false,
          fault: msg.data
        });
        break;
      }
      case Events.STATION_RECOVERED: {
        this.stationRecovered.emit(true);
        break;
      }
      case Events.FLOW_UPDATED: {
        this.flowUpdated.emit(msg.data);
        break;
      }
      case Events.TRANSACTION_COMPLETE: {
        this.transComplete.emit(true);
        break;
      }
      case Events.FILL_POINT_1_COMPLETE: {
        this.fillPoint1Complete.emit(true);
        break;
      }
      case Events.FILL_POINT_2_COMPLETE: {
        this.fillPoint2Complete.emit(true);
        break;
      }
      case Events.CARD_SCANNED: {
        this.cardScanned.emit(msg.data);
        break;
      }
      case Events.NO_FLOW_LOGOFF: {
        this.noFLowLogOff.emit(true);
        break;
      }
      case Events.TRANSACTION_TIME_LIMIT: {
        this.transTimeLimit.emit(true);
        break;
      }
      case Events.LOW_PH: {
        this.lowPh.emit(true);
        break;
      }
      case Events.HIGH_PH: {
        this.highPh.emit(true);
        break;
      }
      case Events.SCALE_READ_ERROR: {
        this.scaleReadError.emit(true);
        break;
      }
      case Events.SCALE_READ_OK: {
        this.scaleReadOK.emit(msg.data);
        break;
      }
      case Events.WATER_STOP_PRESSED: {
        this.waterStopPressed.emit();
        break;
      }
      case Events.CC_TRANS_AUTH_OK: {
        this.ccTransAuthOK.emit(true);
        break;
      }
      case Events.CC_TRANS_AUTH_DECLINE: {
        this.ccTransAuthDecline.emit(true);
        break;
      }
      case Events.CC_TRANS_AUTHORIZING: {
        this.ccTransAuthorizing.emit(true);
        break;
      }
      case Events.CONFIRM_PURCHASE: {
        this.confirmPurchase.emit(msg.data);
      }
      default: {
        this.logger.error(`${this.logID}handleMessage >> event unhandled >> event = ${event}`);
        break;
      }
    }
  }

  public closeSocket(): void {
    this.socket.unsubscribe();
  }

  public sendEvent(event: Events, data?: Object): void {
    if (this.config?.designerTesting) {
      return;
    }

    if (this.debug) {
      this.logger.debug(`${this.logID}sendEvent >> event = ${event}; data = ${JSON.stringify(data)}`);
    }

    this.socket.next({
      "event": event.toString(),
      "data": data,
    })
  }
}

/* #endregion */
/******************************** Authentication ********************************/
/* #region */

@Injectable({
  providedIn: "root",
})
export class AuthService {
  private logID: string = "AuthService.";
  private debug: boolean = !environment.production;
  private BASE_URL: string = "";
  private config: Config | undefined = undefined;
  public userLoggedIn: boolean = false;
  public adminLoggedIn: boolean = false;
  public user: User;
  public inactivityTimer: any | undefined;
  public inactivityTimerSettings: IInactivityConfig;
  // network admin page
  public networkEntries: NetworkEntries = {
    // bridge
    bridgeEnabled: null,
    bridgeMac1: "",
    bridgeMac2: "",
    bridgeGateway: "",
    bridgeNameserver1: "",
    bridgeNameserver2: "",
    bridgeIpAddress: "",
    bridgeCidr: 0,
    // general
    controllerIPaddress: "",
    readerIPaddress: "",
    ntpServer: "",
    // eth0
    eth0Enabled: null,
    eth0Mac: "",
    eth0Gateway: "",
    eth0Nameserver1: "",
    eth0Nameserver2: "",
    eth0IpAddress: "",
    eth0Cidr: 0,
    // eth1
    eth1Enabled: null,
    eth1Mac: "",
    eth1Gateway: "",
    eth1Nameserver1: "",
    eth1Nameserver2: "",
    eth1IpAddress: "",
    eth1Cidr: 0,
    // wifi
    wifiEnabled: null,
    wifiGateway: "",
    wifiNameserver1: "",
    wifiNameserver2: "",
    wifiIpAddress: "",
    wifiCidr: 0,
    wifiSSID: "",
    wifiSSIDpassword: "",
  };
  public networkEntriesDirty: NetworkEntriesDirty = {
    // bridge
    bridgeEnabledDirty: false,
    bridgeMac1Dirty: false,
    bridgeMac2Dirty: false,
    bridgeGatewayDirty: false,
    bridgeNameserver1Dirty: false,
    bridgeNameserver2Dirty: false,
    bridgeIpAddressDirty: false,
    bridgeCidrDirty: false,
    // general
    controllerIPaddressDirty: false,
    readerIPaddressDirty: false,
    ntpServerDirty: false,
    // eth0
    eth0EnabledDirty: false,
    eth0MacDirty: false,
    eth0GatewayDirty: false,
    eth0Nameserver1Dirty: false,
    eth0Nameserver2Dirty: false,
    eth0IpAddressDirty: false,
    eth0CidrDirty: false,
    // eth1
    eth1EnabledDirty: false,
    eth1MacDirty: false,
    eth1GatewayDirty: false,
    eth1Nameserver1Dirty: false,
    eth1Nameserver2Dirty: false,
    eth1IpAddressDirty: false,
    eth1CidrDirty: false,
    // wifi
    wifiEnabledDirty: false,
    wifiGatewayDirty: false,
    wifiNameserver1Dirty: false,
    wifiNameserver2Dirty: false,
    wifiIpAddressDirty: false,
    wifiCidrDirty: false,
    wifiSSIDDirty: false,
    wifiSSIDpasswordDirty: false,
  };
  returnTabstrip: "bridge" | "general" | "eth0" | "eth1" | "wifi" | "commands" = "general";
  // variables before logging in
  public fillPointNum: number = 1;
  public fillPointOneEnterVolume: number = 0;
  public fillPointTwoEnterVolume: number = 0;
  public spanishSelected: boolean = false;
  public editingValue: boolean = false;
  public fillPointOneInUse: boolean = false;
  public fillPointTwoInUse: boolean = false;

  @Output() change: EventEmitter<boolean> = new EventEmitter();

  constructor(
    private http: HttpClient,
    private notificationService: NotificationService,
    private portalogicService: PortalogicService,
    private socketService: SocketService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
    private router: Router,
    private location: Location,
  ) {
    this.BASE_URL = `http://${SERVER}:8080/`;

    // set default user values
    this.user = {
      // account
      "accessNumber": "",
      "accountStatus": 0,
      "accountNumber": 0,
      "accountType": 0, // 1: bill pay, 2: credit pay, 3: pre-pay
      "accountBalance": 0,  // obsolete, use capacityBalance instead
      "capacityBalance": 0,
      "accessPIN": 0,
      "accessCodeID": 0,
      "debitAccount": false,
      // trucks
      "truckNumber": 0,
      "truckActive": false,
      "truckCapacity": 0,
      "truckSpare1": "",
      // volume limits
      "customerVolLimitEnabled": false,
      "customerVolLimit": 0,
      "stationVolLimitEnabled": false,
      "stationVolLimit": 0,
      // other
      "sampleVolumeLevel": 0,
      "defaultProductType": 0,
      // Transaction
      "fillPointNum": 0,
      "requestedVolume": 0,
      "productTypeID": 0,
      "subProductTypeID": 0,
      "manifestNumber": "",
      "spare1": 0,
      "spare2": 0,
      "spare3": 0,
      "spare4": 0,
      "spare5": 0,
      "spare9": 0,
      "spare12": "",
      "spare13": "",
      "spare14": "",
      "flowStarted": false,
      // pickup
      "pickupAddress": "",
      "pickupCity": "",
      "pickupVolume": 0,
      "manifestPickups": [],
      "editPickup": false,
      "editPickupIdx": 0,
    };

    // configure inactivity timer
    this.inactivityTimerSettings = {
      idleTimeoutTime: 10 * 60000,  // convert minutes to milliseconds, default value, set in `getConfig`
      windowResetEvents: ["mousemove", "keypress", "click"],
      timeoutCallback: () => {
        if (this.debug) {
          this.logger.debug(`${this.logID}getConfig >> inactivity limit reached`);
        }

        // show popup
        this.notificationService.show({
          content: "Inactivity Limit Reached",
          cssClass: `hiddenNotification ${
            this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen"
          }`,
          position: { horizontal: "center", vertical: "top" },
          type: { style: "warning", icon: false },  // none, success, error, warning, info
          hideAfter: 5000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });

        // logout
        this.logout(true, true);
      },
    };

    this.getConfig();
  }

  private post(url: string, body: Object): Promise<any> {
    // create headers
    const httpOptions = {
      headers: new HttpHeaders({
        "Content-Type": "application/json",
      })
    };

    return firstValueFrom(this.http.post(this.BASE_URL + url, body, httpOptions));
  }

  private async getConfig() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      // set inactivity timeout
      this.inactivityTimerSettings.idleTimeoutTime = this.config?.screenInactivityLogOffTime * 60000;  // convert minutes to milliseconds
      if (this.debug) {
        this.logger.debug(`${this.logID}getConfig >> inactivityTimerSettings.idleTimeoutTime = ${this.inactivityTimerSettings.idleTimeoutTime}`);
      }
    } catch (error: any) {
      this.logger.error(`${this.logID}getConfig >> error = ${error}`);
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

  public async login(accessNumber: string): Promise<any> {
    try {
      // build data
      const data = {
        "access_number": accessNumber,
      };

      // make POST request
      const response: ValidateAccountIntf = await this.post("validate_account", data);
      if (this.debug) {
        this.logger.debug(`${this.logID}login >> response = ${JSON.stringify(response)}`);
      }

      // create a unique manifest number if one is not entered manually
      let manifestNumber: string = "";
      if (!this.config?.enterManifestScreenUsed) {
        manifestNumber = Chance.default().guid();
      }

      // set data
      this.user = {
        // account
        "accessNumber": accessNumber,
        "accountStatus": response.account_status,
        "accountNumber": response.account_number,
        "accountType": response.account_type,
        "accountBalance": response.account_balance,  // obsolete, use capacityBalance instead
        "capacityBalance": response.truck_capacity_balance,
        "accessPIN": response.access_pin,
        "accessCodeID": response.access_code_id,
        "debitAccount": response.account_status == 3 ? true : false,
        // trucks
        "truckNumber": response.truck_number,
        "truckActive": response.truck_active,
        "truckCapacity": response.truck_capacity,
        "truckSpare1": response.truck_spare1,
        // volume limits
        "customerVolLimitEnabled": response.station_vol_limit_enabled,
        "customerVolLimit": response.customer_vol_limit,
        "stationVolLimitEnabled": response.customer_vol_limit_enabled,
        "stationVolLimit": response.station_vol_limit,
        // other
        "sampleVolumeLevel": response.sample_volume_level,
        "defaultProductType": response.product_type,
        // Transaction
        "fillPointNum": this.fillPointNum,
        "requestedVolume": 0,
        "productTypeID": 0,
        "subProductTypeID": 0,
        "manifestNumber": manifestNumber,
        "spare1": 0,
        "spare2": 0,
        "spare3": 0,
        "spare4": 0,
        "spare5": 0,
        "spare9": 0,
        "spare12": "",
        "spare13": "",
        "spare14": "",
        "flowStarted": false,
        // pickup
        "pickupAddress": "",
        "pickupCity": "",
        "pickupVolume": 0,
        "manifestPickups": [],
        "editPickup": false,
        "editPickupIdx": 0,
      };

      // log data
      this.logger.info(`${this.logID}login >> user logged in >> user = ${JSON.stringify(this.user)}`);
    } catch (error: any) {
      this.logger.error(`${this.logID}login >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async adminLogin(adminCodeEntry: number) {
    try {
      if (adminCodeEntry === this.config?.adminCode) {
        // set boolean
        this.adminLoggedIn = true;

        // navigate
        this.router.navigate(["network"]);
      } else if (adminCodeEntry === this.config?.clearSamplerBottlesCode) {
        // submit
        this.socketService.sendEvent(Events.RESET_SAMPLER);

        // show popup
        this.notificationService.show({
          content: "Sampler bottles reset.",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
          type: { style: "success", icon: false },  // none, success, error, warning, info
          hideAfter: 3000,  // milliseconds
          animation: {
            type: "fade",
            duration: 150, // milliseconds (notif)
          },
        });

        // navigate
        this.location.back();
      } else {
        this.logger.info(`${this.logID}AuthService.adminLogin >> admin login is incorrect >> adminCodeEntry = ${adminCodeEntry}; adminCode = ${this.config?.adminCode}`);
        this.notificationService.show({
          content: "Admin code is incorrect",
          cssClass: this.config?.tenInchScreenUsed ? "notificationTenInchScreen" : "notificationFiveInchScreen",
          position: { horizontal: "center", vertical: "top" },
          type: { style: "error", icon: false },  // none, success, error, warning, info
          hideAfter: 3000,  // milliseconds
          animation: {
            type: "slide",
            duration: 150, // milliseconds (notif)
          },
        });
      }
    } catch (error: any) {
      this.logger.error(`${this.logID}login >> error = ${error}`);
      throw new Error(error.toString());
    }
  }

  public async designerTestingLogin() {
    if (this.debug) {
      this.logger.debug(`${this.logID}designerTestingLogin >> designer testing login`);
    }

    // set data
    this.user = {
      // account
      "accessNumber": "1",
      "accountStatus": 1,
      "accountNumber": 123456,
      "accountType": 1, // 1: bill pay, 2: credit pay, 3: pre-pay
      "accountBalance": 99999,  // obsolete, use capacityBalance instead
      "capacityBalance": 99999,
      "accessPIN": 1111,
      "accessCodeID": 1,
      // "debitAccount": false,
      "debitAccount": true,
      // trucks
      "truckNumber": 1,
      "truckActive": true,
      "truckCapacity": 1000,
      "truckSpare1": "1234567890 1234567890 123",
      // volume limits
      "customerVolLimitEnabled": false,
      "customerVolLimit": 0,
      "stationVolLimitEnabled": false,
      "stationVolLimit": 0,
      // other
      "sampleVolumeLevel": 0,
      "defaultProductType": 1,
      // Transaction
      "fillPointNum": 1,
      "requestedVolume": 99999,
      "productTypeID": 1,
      "subProductTypeID": 1,
      "manifestNumber": "123",
      "spare1": 1234567890,
      "spare2": 654312,
      "spare3": 798465,
      "spare4": 0,
      "spare5": 0,
      "spare9": 154856,
      "spare12": "1234567890 1234567890 123",
      "spare13": "1234567890 1234567890 123",
      "spare14": "1234567890 1234567890 123",
      "flowStarted": false,
      // pickup
      "pickupAddress": "",
      "pickupCity": "",
      "pickupVolume": 0,
      "manifestPickups": [],
      "editPickup": false,
      "editPickupIdx": 0,
    };

    if (this.config?.pickupAddressUsed || this.config?.selectSingleWasteGenScreenUsed || this.config?.enterWgPickupScreenUsed) {
      const manifestNumber = Chance.default().string({
        length: 8
      });

      for (var i = 0; i < this.config?.MaxPickups; i++) {
        this.user?.manifestPickups.push({
          "ManifestNumber": manifestNumber,
          "TruckNumber": Chance.default().integer({
            min: 1,
            max: 100
          }),
          "initials": "ATD",
          "WasteGeneratorID": Chance.default().integer({
            min: 1,
            max: 1000
          }),
          // DataValue
          "Volume": Chance.default().integer({
            min: 100,
            max: 5000
          }),
          "Address": Chance.default().address(),
          "PhoneNumber": Chance.default().phone(),
          "City": Chance.default().city(),
          "State": this.config?.DefaultState,
          "Zip": Chance.default().zip(),
          "WasteGeneratorName": Chance.default().company(),
          "ProductType": Chance.default().integer({
            min: 0,
            max: 9
          }),
          "non_wgn": true,
        });
      }
    }

  }

  public logout(navigate: boolean, sendWSevent: boolean): void {
    try {
      // reset
      this.userLoggedIn = false;
      this.adminLoggedIn = false;
      this.user = {
        // account
        "accessNumber": "",
        "accountStatus": 0,
        "accountNumber": 0,
        "accountType": 0,
        "accountBalance": 0,
        "capacityBalance": 0,
        "accessPIN": 0,
        "accessCodeID": 0,
        "debitAccount": false,
        // trucks
        "truckNumber": 0,
        "truckActive": false,
        "truckCapacity": 0,
        "truckSpare1": "",
        // volume limits
        "customerVolLimitEnabled": false,
        "customerVolLimit": 0,
        "stationVolLimitEnabled": false,
        "stationVolLimit": 0,
        // other
        "sampleVolumeLevel": 0,
        "defaultProductType": 0,
        // Transaction
        "fillPointNum": 0,
        "requestedVolume": 0,
        "productTypeID": 0,
        "subProductTypeID": 0,
        "manifestNumber": "",
        "spare1": 0,
        "spare2": 0,
        "spare3": 0,
        "spare4": 0,
        "spare5": 0,
        "spare9": 0,
        "spare12": "",
        "spare13": "",
        "spare14": "",
        "flowStarted": false,
        // pickup
        "pickupAddress": "",
        "pickupCity": "",
        "pickupVolume": 0,
        "manifestPickups": [],
        "editPickup": false,
        "editPickupIdx": 0,
      };
      this.networkEntries = {
        // bridge
        bridgeEnabled: null,
        bridgeMac1: "",
        bridgeMac2: "",
        bridgeGateway: "",
        bridgeNameserver1: "",
        bridgeNameserver2: "",
        bridgeIpAddress: "",
        bridgeCidr: 0,
        // general
        controllerIPaddress: "",
        readerIPaddress: "",
        ntpServer: "",
        // eth0
        eth0Enabled: null,
        eth0Mac: "",
        eth0Gateway: "",
        eth0Nameserver1: "",
        eth0Nameserver2: "",
        eth0IpAddress: "",
        eth0Cidr: 0,
        // eth1
        eth1Enabled: null,
        eth1Mac: "",
        eth1Gateway: "",
        eth1Nameserver1: "",
        eth1Nameserver2: "",
        eth1IpAddress: "",
        eth1Cidr: 0,
        // wifi
        wifiEnabled: null,
        wifiGateway: "",
        wifiNameserver1: "",
        wifiNameserver2: "",
        wifiIpAddress: "",
        wifiCidr: 0,
        wifiSSID: "",
        wifiSSIDpassword: "",
      };
      this.networkEntriesDirty = {
        // bridge
        bridgeEnabledDirty: false,
        bridgeMac1Dirty: false,
        bridgeMac2Dirty: false,
        bridgeGatewayDirty: false,
        bridgeNameserver1Dirty: false,
        bridgeNameserver2Dirty: false,
        bridgeIpAddressDirty: false,
        bridgeCidrDirty: false,
        // general
        controllerIPaddressDirty: false,
        readerIPaddressDirty: false,
        ntpServerDirty: false,
        // eth0
        eth0EnabledDirty: false,
        eth0MacDirty: false,
        eth0GatewayDirty: false,
        eth0Nameserver1Dirty: false,
        eth0Nameserver2Dirty: false,
        eth0IpAddressDirty: false,
        eth0CidrDirty: false,
        // eth1
        eth1EnabledDirty: false,
        eth1MacDirty: false,
        eth1GatewayDirty: false,
        eth1Nameserver1Dirty: false,
        eth1Nameserver2Dirty: false,
        eth1IpAddressDirty: false,
        eth1CidrDirty: false,
        // wifi
        wifiEnabledDirty: false,
        wifiGatewayDirty: false,
        wifiNameserver1Dirty: false,
        wifiNameserver2Dirty: false,
        wifiIpAddressDirty: false,
        wifiCidrDirty: false,
        wifiSSIDDirty: false,
        wifiSSIDpasswordDirty: false,
      };

      // emit changes
      this.change.emit(this.userLoggedIn);

      // send websocket event
      if (sendWSevent) {
        switch (this.fillPointNum) {
          case 1: {
            this.socketService.sendEvent(Events.USER_1_LOGGED_OUT);
            break;
          }
          case 2: {
            this.socketService.sendEvent(Events.USER_2_LOGGED_OUT);
            break;
          }
          default: {
            this.logger.error(`${this.logID}logout >> fillPointNum unhandled >> fillPointNum = ${this.fillPointNum}`);
            break;
          }
        }
      }

      // reset
      this.fillPointNum = 1;
      this.editingValue = false;

      // log information
      this.logger.info(`${this.logID}logout >> user logged out`);

      // navigate
      if (navigate) {
        this.router.navigate(["home"]);
      }
    } catch (error: any) {
      this.logger.error(`${this.logID}logout >> error = ${error}`);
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

  public startInactivityLogOffTimer() {
    this.inactivityTimer = new InactivityCountdownTimer(this.inactivityTimerSettings); // must be called for each start to prevent bug where activity does not reset timer for some reason
    this.inactivityTimer.start();
  }

  public stopInactivityLogOffTimer() {
    this.inactivityTimer.stop();
    this.inactivityTimer.cleanup();
  }

}

/* #endregion */
