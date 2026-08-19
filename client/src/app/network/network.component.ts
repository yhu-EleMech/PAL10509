import { Component, OnInit, OnDestroy, AfterViewInit, ViewEncapsulation, ViewChild } from '@angular/core';
import { FormGroup, FormBuilder, Validators } from "@angular/forms";
import { Router } from "@angular/router";

// Progress
import { NotificationService } from '@progress/kendo-angular-notification';
import { MaskedTextBoxComponent, NumericTextBoxComponent } from '@progress/kendo-angular-inputs';

// services
import { SocketService, PortalogicService, AuthService } from "../portalogic.service";

// interfaces
import { GridNetworkIntf } from "../interfaces/GridNetworkIntf";
import { eBoxNetworkIntf } from "../interfaces/eBoxNetworkIntf";
import { SubnetDropdownIntf } from "../interfaces/SubnetDropdownIntf";
import { Config } from "../interfaces/config";
import { Events } from "../enum/Events";
import { Fault } from "../interfaces/websocket/fault";

// Icons
import { faPowerOff, faArrowRotateLeft, faArrowRotateRight, faDownload, faCheck, faXmark, faHome } from '@fortawesome/free-solid-svg-icons';

// other
import { NGXLogger } from "ngx-logger";
import * as keypress from 'keypress.js';
import { Subscription } from 'rxjs';
import { environment } from "../../environments/environment";

@Component({
  selector: "app-network",
  templateUrl: "./network.component.html",
  styleUrls: ["./network.component.scss"],
  encapsulation: ViewEncapsulation.None,
})
export class NetworkComponent implements OnInit, AfterViewInit, OnDestroy {
  private logID: string = "NetworkComponent.";
  private debug: boolean = !environment.production;
  loading: boolean = false;
  public config: Config | undefined = undefined;
  // loading statuses
  loadingBridge: boolean = false;
  loadingGeneral: boolean = false;
  loadingEth0: boolean = false;
  loadingEth1: boolean = false;
  loadingWiFi: boolean = false;
  loadingRbtStation: boolean = false;
  loadingShutdownStation: boolean = false;
  loadingRstSampler: boolean = false;
  loadingGetDateTime: boolean = false;
  loadingEnableBypassMode: boolean = false;
  loadingDisableBypassMode: boolean = false;
  // tabstrip selected states
  bridgeSelected: boolean = false;
  generalSelected: boolean = false;
  eth0Selected: boolean = false;
  eth1Selected: boolean = false;
  wifiSelected: boolean = false;
  commandSelected: boolean = false;
  private ipRegex: RegExp = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
  private macRegex: RegExp = /^([0-9A-Fa-f]{2}[:]){5}([0-9A-Fa-f]{2})|([0-9a-fA-F]{4}\\.[0-9a-fA-F]{4}\\.[0-9a-fA-F]{4})$/
  public macAddressMask: string = "AA:AA:AA:AA:AA:AA";
  listener: keypress.Listener = new keypress.Listener();
  // forms
  public BridgeForm: FormGroup;
  public GeneralForm: FormGroup;
  public Eth0Form: FormGroup;
  public Eth1Form: FormGroup;
  public WiFiForm: FormGroup;
  // subnet dropdown list
  subnetMaskCidr: Array<SubnetDropdownIntf> = [{
    subnetMask: "255.255.255.255",
    cidr: 32
  },
  {
    subnetMask: "255.255.255.254",
    cidr: 31
  },
  {
    subnetMask: "255.255.255.252",
    cidr: 30
  },
  {
    subnetMask: "255.255.255.248",
    cidr: 29
  },
  {
    subnetMask: "255.255.255.240",
    cidr: 28
  },
  {
    subnetMask: "255.255.255.224",
    cidr: 27
  },
  {
    subnetMask: "255.255.255.192",
    cidr: 26
  },
  {
    subnetMask: "255.255.255.128",
    cidr: 25
  },
  {
    subnetMask: "255.255.255.0",
    cidr: 24
  },
  {
    subnetMask: "255.255.254.0",
    cidr: 23
  },
  {
    subnetMask: "255.255.252.0",
    cidr: 22
  },
  {
    subnetMask: "255.255.248.0",
    cidr: 21
  },
  {
    subnetMask: "255.255.240.0",
    cidr: 20
  },
  {
    subnetMask: "255.255.224.0",
    cidr: 19
  },
  {
    subnetMask: "255.255.192.0",
    cidr: 18
  },
  {
    subnetMask: "255.255.128.0",
    cidr: 17
  },
  {
    subnetMask: "255.255.0.0",
    cidr: 16
  },
  {
    subnetMask: "255.254.0.0",
    cidr: 15
  },
  {
    subnetMask: "255.252.0.0",
    cidr: 14
  },
  {
    subnetMask: "255.248.0.0",
    cidr: 13
  },
  {
    subnetMask: "255.240.0.0",
    cidr: 12
  },
  {
    subnetMask: "255.224.0.0",
    cidr: 11
  },
  {
    subnetMask: "255.192.0.0",
    cidr: 10
  },
  {
    subnetMask: "255.128.0.0",
    cidr: 9
  },
  {
    subnetMask: "255.0.0.0",
    cidr: 8
  },
  {
    subnetMask: "254.0.0.0",
    cidr: 7
  },
  {
    subnetMask: "252.0.0.0",
    cidr: 6
  },
  {
    subnetMask: "248.0.0.0",
    cidr: 5
  },
  {
    subnetMask: "240.0.0.0",
    cidr: 4
  },
  {
    subnetMask: "224.0.0.0",
    cidr: 3
  },
  {
    subnetMask: "192.0.0.0",
    cidr: 2
  },
  {
    subnetMask: "128.0.0.0",
    cidr: 1
  },
  {
    subnetMask: "0.0.0.0",
    cidr: 0
  }
  ];
  // show/hide forms
  bridgeEnabled: boolean = false;
  eth0Enabled: boolean = false;
  eth1Enabled: boolean = false;
  wifiEnabled: boolean = false;
  // icons
  faArrowRotateLeft = faArrowRotateLeft;
  faPowerOff = faPowerOff;
  faArrowRotateRight = faArrowRotateRight;
  faDownload = faDownload;
  faCheck = faCheck;
  faXmark = faXmark;
  faHome = faHome;
  // subscriptions
  // HTML inputs - bridge
  @ViewChild("bridgeMac1Child", { static: false }) public bridgeMac1Child!: MaskedTextBoxComponent;
  @ViewChild("bridgeMac2Child", { static: false }) public bridgeMac2Child!: MaskedTextBoxComponent;
  @ViewChild("bridgeGatewayChild", { static: false }) public bridgeGatewayChild!: MaskedTextBoxComponent;
  @ViewChild("bridgeNameserver1Child", { static: false }) public bridgeNameserver1Child!: MaskedTextBoxComponent;
  @ViewChild("bridgeNameserver2Child", { static: false }) public bridgeNameserver2Child!: MaskedTextBoxComponent;
  @ViewChild("bridgeIpAddressChild", { static: false }) public bridgeIpAddressChild!: MaskedTextBoxComponent;
  // HTML inputs - general
  @ViewChild("controllerIPaddressChild", { static: false }) public controllerIPaddressChild!: MaskedTextBoxComponent;
  @ViewChild("readerIPaddressChild", { static: false }) public readerIPaddressChild!: MaskedTextBoxComponent;
  @ViewChild("ntpServerChild", { static: false }) public ntpServerChild!: MaskedTextBoxComponent;
  // HTML inputs - eth0
  @ViewChild("eth0MacChild", { static: false }) public eth0MacChild!: MaskedTextBoxComponent;
  @ViewChild("eth0GatewayChild", { static: false }) public eth0GatewayChild!: MaskedTextBoxComponent;
  @ViewChild("eth0Nameserver1Child", { static: false }) public eth0Nameserver1Child!: MaskedTextBoxComponent;
  @ViewChild("eth0Nameserver2Child", { static: false }) public eth0Nameserver2Child!: MaskedTextBoxComponent;
  @ViewChild("eth0IpAddressChild", { static: false }) public eth0IpAddressChild!: MaskedTextBoxComponent;
  // HTML inputs - eth1
  @ViewChild("eth1MacChild", { static: false }) public eth1MacChild!: MaskedTextBoxComponent;
  @ViewChild("eth1GatewayChild", { static: false }) public eth1GatewayChild!: MaskedTextBoxComponent;
  @ViewChild("eth1Nameserver1Child", { static: false }) public eth1Nameserver1Child!: MaskedTextBoxComponent;
  @ViewChild("eth1Nameserver2Child", { static: false }) public eth1Nameserver2Child!: MaskedTextBoxComponent;
  @ViewChild("eth1IpAddressChild", { static: false }) public eth1IpAddressChild!: MaskedTextBoxComponent;
  // HTML inputs - wifi
  @ViewChild("wifiGatewayChild", { static: false }) public wifiGatewayChild!: MaskedTextBoxComponent;
  @ViewChild("wifiNameserver1Child", { static: false }) public wifiNameserver1Child!: MaskedTextBoxComponent;
  @ViewChild("wifiNameserver2Child", { static: false }) public wifiNameserver2Child!: MaskedTextBoxComponent;
  @ViewChild("wifiSSIDChild", { static: false }) public wifiSSIDChild!: MaskedTextBoxComponent;
  @ViewChild("wifissidPasswordChild", { static: false }) public wifissidPasswordChild!: MaskedTextBoxComponent;
  @ViewChild("wifiIpAddressChild", { static: false }) public wifiIpAddressChild!: MaskedTextBoxComponent;

  constructor(
    private socketService: SocketService,
    private portalogicService: PortalogicService,
    private authService: AuthService,
    private router: Router,
    private notificationService: NotificationService,
    private logger: NGXLogger,
    private formBuilder: FormBuilder,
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
      }, { // F5 key (up arrow)
        "keys": "f5",
        "prevent_default": true,
        "prevent_repeat": true,
      }, { // enter key
        "keys": "enter",
        "prevent_default": true,
        "prevent_repeat": true,
      }
    ]);

    // setup forms
    this.BridgeForm = this.formBuilder.group({
      enabled: false,
      mac1: [{ value: "", disabled: false }, [Validators.required, Validators.pattern(this.macRegex)]],
      mac2: [{ value: "", disabled: false }, [Validators.required, Validators.pattern(this.macRegex)]],
      gateway: ["", Validators.pattern(this.ipRegex)],
      nameserver1: ["", Validators.pattern(this.ipRegex)],
      nameserver2: ["", Validators.pattern(this.ipRegex)],
      ipAddress: ["", [Validators.required, Validators.pattern(this.ipRegex)]],
      cidr: ["", Validators.required],
    });
    this.GeneralForm = this.formBuilder.group({
      controllerIPaddress: ["", [Validators.required, Validators.pattern(this.ipRegex)]],
      readerIPaddress: ["", [Validators.pattern(this.ipRegex)]],
      ntpServer: ["", [Validators.pattern(this.ipRegex)]],
    });
    this.Eth0Form = this.formBuilder.group({
      enabled: false,
      mac: [{ value: "", disabled: false }, [Validators.required, Validators.pattern(this.macRegex)]],
      gateway: ["", Validators.pattern(this.ipRegex)],
      nameserver1: ["", Validators.pattern(this.ipRegex)],
      nameserver2: ["", Validators.pattern(this.ipRegex)],
      ipAddress: ["", [Validators.required, Validators.pattern(this.ipRegex)]],
      cidr: ["", Validators.required],
    });
    this.Eth1Form = this.formBuilder.group({
      enabled: false,
      mac: [{ value: "", disabled: false }, [Validators.required, Validators.pattern(this.macRegex)]],
      gateway: ["", Validators.pattern(this.ipRegex)],
      nameserver1: ["", Validators.pattern(this.ipRegex)],
      nameserver2: ["", Validators.pattern(this.ipRegex)],
      ipAddress: ["", [Validators.required, Validators.pattern(this.ipRegex)]],
      cidr: ["", Validators.required],
    });
    this.WiFiForm = this.formBuilder.group({
      enabled: false,
      gateway: ["", Validators.pattern(this.ipRegex)],
      nameserver1: ["", Validators.pattern(this.ipRegex)],
      nameserver2: ["", Validators.pattern(this.ipRegex)],
      ssid: ["", Validators.required],
      ssidPassword: "",
      ipAddress: ["", [Validators.pattern(this.ipRegex), Validators.required]],
      cidr: ["", Validators.required],
    });

    // subscribe to form changes
    this.BridgeForm.get("enabled")!.valueChanges.subscribe((enabled: boolean) => {
      // set boolean
      this.bridgeEnabled = enabled;

      if (enabled) {
        // enable required fields
        this.BridgeForm.controls["mac1"].enable();
        this.BridgeForm.controls["mac2"].enable();
        this.BridgeForm.controls["ipAddress"].enable();
        this.BridgeForm.controls["cidr"].enable();
      } else {
        // reset fields
        this.BridgeForm.controls["mac1"].patchValue("");
        this.BridgeForm.controls["mac2"].patchValue("");
        this.BridgeForm.controls["gateway"].patchValue("");
        this.BridgeForm.controls["nameserver1"].patchValue("");
        this.BridgeForm.controls["nameserver2"].patchValue("");
        this.BridgeForm.controls["ipAddress"].patchValue("");
        this.BridgeForm.controls["cidr"].patchValue(null);

        // disable required fields
        this.BridgeForm.controls["mac1"].disable();
        this.BridgeForm.controls["mac2"].disable();
        this.BridgeForm.controls["ipAddress"].disable();
        this.BridgeForm.controls["cidr"].disable();
      }
    });
    this.Eth0Form.get("enabled")!.valueChanges.subscribe((enabled: boolean) => {
      // set boolean
      this.eth0Enabled = enabled;

      if (enabled) {
        // enable required fields
        this.Eth0Form.controls["mac"].enable();
        this.Eth0Form.controls["ipAddress"].enable();
        this.Eth0Form.controls["cidr"].enable();
      } else {
        // reset fields
        this.Eth0Form.controls["mac"].patchValue("");
        this.Eth0Form.controls["gateway"].patchValue("");
        this.Eth0Form.controls["nameserver1"].patchValue("");
        this.Eth0Form.controls["nameserver2"].patchValue("");
        this.Eth0Form.controls["ipAddress"].patchValue("");
        this.Eth0Form.controls["cidr"].patchValue(null);

        // disable required fields
        this.Eth0Form.controls["mac"].disable();
        this.Eth0Form.controls["ipAddress"].disable();
        this.Eth0Form.controls["cidr"].disable();
      }
    });
    this.Eth1Form.get("enabled")!.valueChanges.subscribe((enabled: boolean) => {
      // set boolean
      this.eth1Enabled = enabled;

      if (enabled) {
        // enable required fields
        this.Eth1Form.controls["mac"].enable();
        this.Eth1Form.controls["ipAddress"].enable();
        this.Eth1Form.controls["cidr"].enable();
      } else {
        // reset fields
        this.Eth1Form.controls["mac"].patchValue("");
        this.Eth1Form.controls["gateway"].patchValue("");
        this.Eth1Form.controls["nameserver1"].patchValue("");
        this.Eth1Form.controls["nameserver2"].patchValue("");
        this.Eth1Form.controls["ipAddress"].patchValue("");
        this.Eth1Form.controls["cidr"].patchValue(null);

        // disable required fields
        this.Eth1Form.controls["mac"].disable();
        this.Eth1Form.controls["ipAddress"].disable();
        this.Eth1Form.controls["cidr"].disable();
      }
    });
    this.WiFiForm.get("enabled")!.valueChanges.subscribe((enabled: boolean) => {
      // set boolean
      this.wifiEnabled = enabled;

      if (enabled) {
        // enable required fields
        this.WiFiForm.controls["ssid"].enable();
        this.WiFiForm.controls["ipAddress"].enable();
        this.WiFiForm.controls["cidr"].enable();
      } else {
        // reset fields
        this.WiFiForm.controls["gateway"].patchValue("");
        this.WiFiForm.controls["nameserver1"].patchValue("");
        this.WiFiForm.controls["nameserver2"].patchValue("");
        this.WiFiForm.controls["ssid"].patchValue("");
        this.WiFiForm.controls["ssidPassword"].patchValue("");
        this.WiFiForm.controls["ipAddress"].patchValue("");
        this.WiFiForm.controls["cidr"].patchValue(null);

        // disable required fields
        this.WiFiForm.controls["ssid"].disable();
        this.WiFiForm.controls["ipAddress"].disable();
        this.WiFiForm.controls["cidr"].disable();
      }
    });

    // set selected tabstrip
    switch (this.authService.returnTabstrip) {
      case "bridge":
        this.bridgeSelected = true;
        break;
      case "general":
        this.generalSelected = true;
        break;
      case "eth0":
        this.eth0Selected = true;
        break;
      case "eth1":
        this.eth1Selected = true;
        break;
      case "wifi":
        this.wifiSelected = true;
        break;
      case "commands":
        this.commandSelected = true;
        break;
      default:
        this.logger.error(`${this.logID}ngAfterViewChecked >> returnTabstrip unhandled; returnTabstrip = ${this.authService.returnTabstrip}`);
        break;
    }
  }

  async ngOnInit() {
    try {
      // get config
      this.config = await this.portalogicService.getConfig();

      await this.refreshNetwork();

      this.loadFieldEntries();
    } catch (error: any) {
      this.logger.error(`${this.logID}ngAfterViewChecked >> error = ${error}`);
    }
  }

  ngAfterViewInit() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngAfterViewInit >> view initialized`);
    }

    // emit new screen
    this.socketService.sendEvent(Events.NEW_SCREEN, { screen: 131 });
  }

  async refreshNetwork() {
    try {
      // show loading icon
      this.loading = true;

      // get eBox network
      const eBoxNetwork: eBoxNetworkIntf = await this.portalogicService.getNetwork();

      // set form data
      this.BridgeForm.setValue({
        "enabled": eBoxNetwork.br0_addresses.length ? true : false,
        "mac1": eBoxNetwork.eth0_mac,
        "mac2": eBoxNetwork.eth1_mac,
        "gateway": eBoxNetwork.br0_gateway,
        "nameserver1": eBoxNetwork.br0_nameservers.length ? eBoxNetwork.br0_nameservers[0] : "",
        "nameserver2": eBoxNetwork.br0_nameservers.length > 1 ? eBoxNetwork.br0_nameservers[1] : "",
        "ipAddress": eBoxNetwork.br0_addresses.length ? eBoxNetwork.br0_addresses[0].split("/")[0] : "",
        "cidr": eBoxNetwork.br0_addresses.length ? parseInt(eBoxNetwork.br0_addresses[0].split("/")[1]) : null,
      });
      this.Eth0Form.setValue({
        "enabled": eBoxNetwork.eth0_addresses.length ? true : false,
        "mac": eBoxNetwork.eth0_mac,
        "gateway": eBoxNetwork.eth0_gateway,
        "nameserver1": eBoxNetwork.eth0_nameservers.length ? eBoxNetwork.eth0_nameservers[0] : "",
        "nameserver2": eBoxNetwork.eth0_nameservers.length > 1 ? eBoxNetwork.eth0_nameservers[1] : "",
        "ipAddress": eBoxNetwork.eth0_addresses.length ? eBoxNetwork.eth0_addresses[0].split("/")[0] : "",
        "cidr": eBoxNetwork.eth0_addresses.length ? parseInt(eBoxNetwork.eth0_addresses[0].split("/")[1]) : null,
      });
      this.Eth1Form.setValue({
        "enabled": eBoxNetwork.eth1_addresses.length ? true : false,
        "mac": eBoxNetwork.eth1_mac,
        "gateway": eBoxNetwork.eth1_gateway,
        "nameserver1": eBoxNetwork.eth1_nameservers.length ? eBoxNetwork.eth1_nameservers[0] : "",
        "nameserver2": eBoxNetwork.eth1_nameservers.length > 1 ? eBoxNetwork.eth1_nameservers[1] : "",
        "ipAddress": eBoxNetwork.eth1_addresses.length ? eBoxNetwork.eth1_addresses[0].split("/")[0] : "",
        "cidr": eBoxNetwork.eth1_addresses.length ? parseInt(eBoxNetwork.eth1_addresses[0].split("/")[1]) : null,
      });
      this.GeneralForm.setValue({
        "controllerIPaddress": eBoxNetwork.contr_ip_addr,
        "readerIPaddress": eBoxNetwork.reader_ip_addr,
        "ntpServer": eBoxNetwork.ntp_server,
      });
      this.WiFiForm.setValue({
        "enabled": eBoxNetwork.wifi_addresses.length ? true : false,
        "gateway": eBoxNetwork.wifi_gateway,
        "nameserver1": eBoxNetwork.wifi_nameservers.length ? eBoxNetwork.wifi_nameservers[0] : "",
        "nameserver2": eBoxNetwork.wifi_nameservers.length > 1 ? eBoxNetwork.wifi_nameservers[1] : "",
        "ssid": eBoxNetwork.wifi_ssid,
        "ssidPassword": eBoxNetwork.wifi_ssid_password,
        "ipAddress": eBoxNetwork.wifi_addresses.length ? eBoxNetwork.wifi_addresses[0].split("/")[0] : "",
        "cidr": eBoxNetwork.wifi_addresses.length ? parseInt(eBoxNetwork.wifi_addresses[0].split("/")[1]) : null,
      });

      // show popup
      this.notificationService.show({
        content: "Data refreshed.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 2000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loading = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}refreshNetwork >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loading = false;
    }
  }

  private loadFieldEntries() {
    // bridge
    if (this.authService.networkEntriesDirty.bridgeEnabledDirty) {
      this.BridgeForm.controls["enabled"].patchValue(this.authService.networkEntries.bridgeEnabled);
    }
    if (this.authService.networkEntriesDirty.bridgeMac1Dirty) {
      this.BridgeForm.controls["mac1"].patchValue(this.authService.networkEntries.bridgeMac1);
    }
    if (this.authService.networkEntriesDirty.bridgeMac2Dirty) {
      this.BridgeForm.controls["mac2"].patchValue(this.authService.networkEntries.bridgeMac2);
    }
    if (this.authService.networkEntriesDirty.bridgeGatewayDirty) {
      this.BridgeForm.controls["gateway"].patchValue(this.authService.networkEntries.bridgeGateway);
    }
    if (this.authService.networkEntriesDirty.bridgeNameserver1Dirty) {
      this.BridgeForm.controls["nameserver1"].patchValue(this.authService.networkEntries.bridgeNameserver1);
    }
    if (this.authService.networkEntriesDirty.bridgeNameserver2Dirty) {
      this.BridgeForm.controls["nameserver2"].patchValue(this.authService.networkEntries.bridgeNameserver2);
    }
    if (this.authService.networkEntriesDirty.bridgeIpAddressDirty) {
      this.BridgeForm.controls["ipAddress"].patchValue(this.authService.networkEntries.bridgeIpAddress);
    }
    if (this.authService.networkEntriesDirty.bridgeCidrDirty) {
      this.BridgeForm.controls["cidr"].patchValue(this.authService.networkEntries.bridgeCidr);
    }

    // general
    if (this.authService.networkEntriesDirty.controllerIPaddressDirty) {
      this.GeneralForm.controls["controllerIPaddress"].patchValue(this.authService.networkEntries.controllerIPaddress);
    }
    if (this.authService.networkEntriesDirty.readerIPaddressDirty) {
      this.GeneralForm.controls["readerIPaddress"].patchValue(this.authService.networkEntries.readerIPaddress);
    }
    if (this.authService.networkEntriesDirty.ntpServerDirty) {
      this.GeneralForm.controls["ntpServer"].patchValue(this.authService.networkEntries.ntpServer);
    }

    // eth0
    if (this.authService.networkEntriesDirty.eth0EnabledDirty) {
      this.Eth0Form.controls["enabled"].patchValue(this.authService.networkEntries.eth0Enabled);
    }
    if (this.authService.networkEntriesDirty.eth0MacDirty) {
      this.Eth0Form.controls["mac"].patchValue(this.authService.networkEntries.eth0Mac);
    }
    if (this.authService.networkEntriesDirty.eth0GatewayDirty) {
      this.Eth0Form.controls["gateway"].patchValue(this.authService.networkEntries.eth0Gateway);
    }
    if (this.authService.networkEntriesDirty.eth0Nameserver1Dirty) {
      this.Eth0Form.controls["nameserver1"].patchValue(this.authService.networkEntries.eth0Nameserver1);
    }
    if (this.authService.networkEntriesDirty.eth0Nameserver2Dirty) {
      this.Eth0Form.controls["nameserver2"].patchValue(this.authService.networkEntries.eth0Nameserver2);
    }
    if (this.authService.networkEntriesDirty.eth0IpAddressDirty) {
      this.Eth0Form.controls["ipAddress"].patchValue(this.authService.networkEntries.eth0IpAddress);
    }
    if (this.authService.networkEntriesDirty.eth0CidrDirty) {
      this.Eth0Form.controls["cidr"].patchValue(this.authService.networkEntries.eth0Cidr);
    }

    // eth1
    if (this.authService.networkEntriesDirty.eth1EnabledDirty) {
      this.Eth1Form.controls["enabled"].patchValue(this.authService.networkEntries.eth1Enabled);
    }
    if (this.authService.networkEntriesDirty.eth1MacDirty) {
      this.Eth1Form.controls["mac"].patchValue(this.authService.networkEntries.eth1Mac);
    }
    if (this.authService.networkEntriesDirty.eth1GatewayDirty) {
      this.Eth1Form.controls["gateway"].patchValue(this.authService.networkEntries.eth1Gateway);
    }
    if (this.authService.networkEntriesDirty.eth1Nameserver1Dirty) {
      this.Eth1Form.controls["nameserver1"].patchValue(this.authService.networkEntries.eth1Nameserver1);
    }
    if (this.authService.networkEntriesDirty.eth1Nameserver2Dirty) {
      this.Eth1Form.controls["nameserver2"].patchValue(this.authService.networkEntries.eth1Nameserver2);
    }
    if (this.authService.networkEntriesDirty.eth1IpAddressDirty) {
      this.Eth1Form.controls["ipAddress"].patchValue(this.authService.networkEntries.eth1IpAddress);
    }
    if (this.authService.networkEntriesDirty.eth1CidrDirty) {
      this.Eth1Form.controls["cidr"].patchValue(this.authService.networkEntries.eth1Cidr);
    }

    // wifi
    if (this.authService.networkEntriesDirty.wifiEnabledDirty) {
      this.WiFiForm.controls["enabled"].patchValue(this.authService.networkEntries.wifiEnabled);
    }
    if (this.authService.networkEntriesDirty.wifiGatewayDirty) {
      this.WiFiForm.controls["gateway"].patchValue(this.authService.networkEntries.wifiGateway);
    }
    if (this.authService.networkEntriesDirty.wifiNameserver1Dirty) {
      this.WiFiForm.controls["nameserver1"].patchValue(this.authService.networkEntries.wifiNameserver1);
    }
    if (this.authService.networkEntriesDirty.wifiNameserver2Dirty) {
      this.WiFiForm.controls["nameserver2"].patchValue(this.authService.networkEntries.wifiNameserver2);
    }
    if (this.authService.networkEntriesDirty.wifiSSIDDirty) {
      this.WiFiForm.controls["ssid"].patchValue(this.authService.networkEntries.wifiSSID);
    }
    if (this.authService.networkEntriesDirty.wifiSSIDpasswordDirty) {
      this.WiFiForm.controls["ssidPassword"].patchValue(this.authService.networkEntries.wifiSSIDpassword);
    }
    if (this.authService.networkEntriesDirty.wifiIpAddressDirty) {
      this.WiFiForm.controls["ipAddress"].patchValue(this.authService.networkEntries.wifiIpAddress);
    }
    if (this.authService.networkEntriesDirty.wifiCidrDirty) {
      this.WiFiForm.controls["cidr"].patchValue(this.authService.networkEntries.wifiCidr);
    }

  }

  // Submit buttons

  async onSubmitGeneral(e: any) {
    try {
      if (this.debug) {
        this.logger.debug(`${this.logID}onSubmitGeneral >> ${JSON.stringify(e.value)}`);
      }

      // show loading icon
      this.loadingGeneral = true;

      // send data
      await this.portalogicService.submitGeneral(e.value);

      // reset dirty states
      this.authService.networkEntriesDirty.controllerIPaddressDirty = false;
      this.authService.networkEntriesDirty.readerIPaddressDirty = false;
      this.authService.networkEntriesDirty.ntpServerDirty = false;

      // show popup
      this.notificationService.show({
        content: "General settings saved.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingGeneral = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}onSubmitGeneral >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loadingGeneral = false;
    }
  }

  async onSubmitBridge(e: any) {
    try {
      if (this.debug) {
        this.logger.debug(`${this.logID}onSubmitBridge >> e.value = ${JSON.stringify(e.value)}`);
      }

      // show loading icon
      this.loadingBridge = true;

      // build nameservers
      const nameservers: Array<string> = [];
      if (e.value.nameserver1) {
        nameservers.push(e.value.nameserver1);
      }
      if (e.value.nameserver2) {
        nameservers.push(e.value.nameserver2);
      }

      // build data
      const addresses: Array<string> = [
        `${e.value.ipAddress}/${e.value.cidr}`
      ];

      // send data
      await this.portalogicService.submitBridge(e.value.mac1, e.value.mac2, e.value.gateway, addresses, nameservers);

      // reset dirty states
      this.authService.networkEntriesDirty.bridgeEnabledDirty = false;
      this.authService.networkEntriesDirty.bridgeMac1Dirty = false;
      this.authService.networkEntriesDirty.bridgeMac2Dirty = false;
      this.authService.networkEntriesDirty.bridgeGatewayDirty = false;
      this.authService.networkEntriesDirty.bridgeNameserver1Dirty = false;
      this.authService.networkEntriesDirty.bridgeNameserver2Dirty = false;
      this.authService.networkEntriesDirty.bridgeIpAddressDirty = false;
      this.authService.networkEntriesDirty.bridgeCidrDirty = false;

      // show popup
      this.notificationService.show({
        content: "Bridge saved.  Please wait for settings to take affect.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingBridge = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}onSubmitBridge >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loadingBridge = false;
    }
  }

  async onSubmitEth0(e: any) {
    try {
      if (this.debug) {
        this.logger.debug(`${this.logID}onSubmitEth0 >> e.value = ${JSON.stringify(e.value)}`);
      }

      // validate
      if (!this.validateNetwork()) {
        return;
      }

      // show loading icon
      this.loadingEth0 = true;

      // build nameservers
      const nameservers: Array<string> = [];
      if (e.value.nameserver1) {
        nameservers.push(e.value.nameserver1);
      }
      if (e.value.nameserver2) {
        nameservers.push(e.value.nameserver2);
      }

      // build data
      const addresses: Array<string> = [
        `${e.value.ipAddress}/${e.value.cidr}`
      ];

      // send data
      await this.portalogicService.submitEth(1, e.value.mac, e.value.gateway, addresses, nameservers, !this.eth0Enabled);

      // reset dirty states
      this.authService.networkEntriesDirty.eth0EnabledDirty = false;
      this.authService.networkEntriesDirty.eth0MacDirty = false;
      this.authService.networkEntriesDirty.eth0GatewayDirty = false;
      this.authService.networkEntriesDirty.eth0Nameserver1Dirty = false;
      this.authService.networkEntriesDirty.eth0Nameserver2Dirty = false;
      this.authService.networkEntriesDirty.eth0IpAddressDirty = false;
      this.authService.networkEntriesDirty.eth0CidrDirty = false;

      // show popup
      this.notificationService.show({
        content: "Ethernet 1 saved.  Please wait for settings to take affect.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingEth0 = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}onSubmitEth0 >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loadingEth0 = false;
    }
  }

  async onSubmitEth1(e: any) {
    try {
      if (this.debug) {
        this.logger.debug(`${this.logID}onSubmitEth1 >> e.value = ${JSON.stringify(e.value)}`);
      }

      // validate
      if (!this.validateNetwork()) {
        return;
      }

      // show loading icon
      this.loadingEth1 = true;

      // build nameservers
      const nameservers: Array<string> = [];
      if (e.value.nameserver1) {
        nameservers.push(e.value.nameserver1);
      }
      if (e.value.nameserver2) {
        nameservers.push(e.value.nameserver2);
      }

      // build data
      const addresses: Array<string> = [
        `${e.value.ipAddress}/${e.value.cidr}`
      ];

      // send data
      await this.portalogicService.submitEth(2, e.value.mac, e.value.gateway, addresses, nameservers, !this.eth1Enabled);

      // reset dirty states
      this.authService.networkEntriesDirty.eth1EnabledDirty = false;
      this.authService.networkEntriesDirty.eth1MacDirty = false;
      this.authService.networkEntriesDirty.eth1GatewayDirty = false;
      this.authService.networkEntriesDirty.eth1Nameserver1Dirty = false;
      this.authService.networkEntriesDirty.eth1Nameserver2Dirty = false;
      this.authService.networkEntriesDirty.eth1IpAddressDirty = false;
      this.authService.networkEntriesDirty.eth1CidrDirty = false;

      // show popup
      this.notificationService.show({
        content: "Ethernet 2 saved.  Please wait for settings to take affect.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingEth1 = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}onSubmitEth1 >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loadingEth1 = false;
    }
  }

  async onSubmitWiFi(e: any) {
    try {
      if (this.debug) {
        this.logger.debug(`${this.logID}onSubmitWiFi >> e.value = ${JSON.stringify(e.value)}`);
      }

      // validate
      if (!this.validateNetwork()) {
        return;
      }

      // show loading icon
      this.loadingWiFi = true;

      // build nameservers
      const nameservers: Array<string> = [];
      if (e.value.nameserver1) {
        nameservers.push(e.value.nameserver1);
      }
      if (e.value.nameserver2) {
        nameservers.push(e.value.nameserver2);
      }

      // build data
      const addresses: Array<string> = [
        `${e.value.ipAddress}/${e.value.cidr}`
      ];

      // send data
      await this.portalogicService.submitWiFi(e.value.gateway, addresses, nameservers, !this.wifiEnabled, e.value.ssid, e.value.ssidPassword);

      // reset dirty states
      this.authService.networkEntriesDirty.wifiEnabledDirty = false;
      this.authService.networkEntriesDirty.wifiGatewayDirty = false;
      this.authService.networkEntriesDirty.wifiNameserver1Dirty = false;
      this.authService.networkEntriesDirty.wifiNameserver2Dirty = false;
      this.authService.networkEntriesDirty.wifiIpAddressDirty = false;
      this.authService.networkEntriesDirty.wifiCidrDirty = false;
      this.authService.networkEntriesDirty.wifiSSIDDirty = false;
      this.authService.networkEntriesDirty.wifiSSIDpasswordDirty = false;

      // show popup
      this.notificationService.show({
        content: "Wi-Fi saved.  Please wait for settings to take affect.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingWiFi = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}onSubmitWiFi >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loadingWiFi = false;
    }
  }

  // bridge events

  bridgeEnabledChange(enabled: boolean) {
    this.authService.networkEntries.bridgeEnabled = enabled;
    this.authService.networkEntriesDirty.bridgeEnabledDirty = true;
  }

  bridgeMac1Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "LAN 1 MAC ADDRESS",
      userField: "bridgeMac1",
      userFieldType: "macAddress",
      kbMaxLength: 17,
      returnRoute: "network",
      currentValue: this.bridgeMac1Child.value,
    }
    this.authService.returnTabstrip = "bridge";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  bridgeMac2Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "LAN 2 MAC ADDRESS",
      userField: "bridgeMac1",
      userFieldType: "macAddress",
      kbMaxLength: 17,
      returnRoute: "network",
      currentValue: this.bridgeMac1Child.value,
    }
    this.authService.returnTabstrip = "bridge";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  bridgeGatewayFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "GATEWAY",
      userField: "bridgeGateway",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.bridgeGatewayChild.value,
    }
    this.authService.returnTabstrip = "bridge";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  bridgeNameserver1Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 1",
      userField: "bridgeNameserver1",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.bridgeNameserver1Child.value,
    }
    this.authService.returnTabstrip = "bridge";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  bridgeNameserver2Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 2",
      userField: "bridgeNameserver2",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.bridgeNameserver2Child.value,
    }
    this.authService.returnTabstrip = "bridge";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  bridgeIpAddressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "IP ADDRESS",
      userField: "bridgeIpAddress",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.bridgeIpAddressChild.value,
    }
    this.authService.returnTabstrip = "bridge";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  gatewayCidrChange(cidr: number) {
    this.authService.networkEntries.bridgeCidr = cidr;
  }

  // general events

  controllerIPaddressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "CONTROLLER",
      userField: "controllerIPaddress",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.controllerIPaddressChild.value,
    }
    this.authService.returnTabstrip = "general";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  readerIPaddressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "CARD READER",
      userField: "readerIPaddress",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.readerIPaddressChild.value,
    }
    this.authService.returnTabstrip = "general";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  ntpServerFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NTP SERVER",
      userField: "ntpServer",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.ntpServerChild.value,
    }
    this.authService.returnTabstrip = "general";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  // eth0 events

  eth0EnabledChange(enabled: boolean) {
    this.authService.networkEntries.eth0Enabled = enabled;
    this.authService.networkEntriesDirty.eth0EnabledDirty = true;
  }

  eth0MacFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "LAN 1 MAC ADDRESS",
      userField: "eth0Mac",
      userFieldType: "macAddress",
      kbMaxLength: 17,
      returnRoute: "network",
      currentValue: this.eth0MacChild.value,
    }
    this.authService.returnTabstrip = "eth0";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth0GatewayFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "GATEWAY",
      userField: "eth0Gateway",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth0GatewayChild.value,
    }
    this.authService.returnTabstrip = "eth0";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth0Nameserver1Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 1",
      userField: "eth0Nameserver1",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth0Nameserver1Child.value,
    }
    this.authService.returnTabstrip = "eth0";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth0Nameserver2Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 2",
      userField: "eth0Nameserver2",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth0Nameserver2Child.value,
    }
    this.authService.returnTabstrip = "eth0";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth0IpAddressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "IP ADDRESS",
      userField: "eth0IpAddress",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth0IpAddressChild.value,
    }
    this.authService.returnTabstrip = "eth0";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth0CidrChange(cidr: number) {
    this.authService.networkEntries.eth0Cidr = cidr;
  }

  // eth1 events

  eth1EnabledChange(enabled: boolean) {
    this.authService.networkEntries.eth1Enabled = enabled;
    this.authService.networkEntriesDirty.eth1EnabledDirty = true;
  }

  eth1MacFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "LAN 2 MAC ADDRESS",
      userField: "eth1Mac",
      userFieldType: "macAddress",
      kbMaxLength: 17,
      returnRoute: "network",
      currentValue: this.eth1MacChild.value,
    }
    this.authService.returnTabstrip = "eth1";

    // navigate
    this.router.navigate(["field-entry"]);
  }
  eth1GatewayFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "GATEWAY",
      userField: "eth1Gateway",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth1GatewayChild.value,
    }
    this.authService.returnTabstrip = "eth1";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth1Nameserver1Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 1",
      userField: "eth1Nameserver1",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth1Nameserver1Child.value,
    }
    this.authService.returnTabstrip = "eth1";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth1Nameserver2Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 2",
      userField: "eth1Nameserver2",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth1Nameserver2Child.value,
    }
    this.authService.returnTabstrip = "eth1";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth1IpAddressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "IP ADDRESS",
      userField: "eth1IpAddress",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.eth1IpAddressChild.value,
    }
    this.authService.returnTabstrip = "eth1";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  eth1CidrChange(cidr: number) {
    this.authService.networkEntries.eth1Cidr = cidr;
  }

  // wifi events

  wifiEnabledChange(enabled: boolean) {
    this.authService.networkEntries.wifiEnabled = enabled;
    this.authService.networkEntriesDirty.wifiEnabledDirty = true;
  }

  wifiGatewayFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "GATEWAY",
      userField: "wifiGateway",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.wifiGatewayChild.value,
    }
    this.authService.returnTabstrip = "wifi";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  wifiNameserver1Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 1",
      userField: "wifiNameserver1",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.wifiNameserver1Child.value,
    }
    this.authService.returnTabstrip = "wifi";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  wifiNameserver2Focus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "NAMESERVER 2",
      userField: "wifiNameserver2",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.wifiNameserver2Child.value,
    }
    this.authService.returnTabstrip = "wifi";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  wifiSSIDFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "WIFI SSID",
      userField: "wifiSSID",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.wifiSSIDChild.value,
    }
    this.authService.returnTabstrip = "wifi";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  wifissidPasswordFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "WIFI SSID PASSWORD",
      userField: "wifiSSIDpassword",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.wifissidPasswordChild.value,
    }
    this.authService.returnTabstrip = "wifi";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  wifiIpAddressFocus() {
    // set transfer data
    this.portalogicService.fieldEntryData = {
      userFieldTitle: "IP ADDRESS",
      userField: "wifiIpAddress",
      userFieldType: "ipAddress",
      kbMaxLength: 15,
      returnRoute: "network",
      currentValue: this.wifiIpAddressChild.value,
    }
    this.authService.returnTabstrip = "wifi";

    // navigate
    this.router.navigate(["field-entry"]);
  }

  wifiCidrChange(cidr: number) {
    this.authService.networkEntries.wifiCidr = cidr;
  }

  // commands

  async rebootStation() {
    try {
      // show loading icon
      this.loadingRbtStation = true;

      // submit
      await this.portalogicService.runCommand("reboot_station");

      // show popup
      this.notificationService.show({
        content: "Station rebooted.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingRbtStation = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}rebootStation >> error = ${error}`);
      this.loadingRbtStation = false;
    }
  }

  async shutdownStation() {
    try {
      // show loading icon
      this.loadingShutdownStation = true;

      // submit
      await this.portalogicService.runCommand("shutdown_station");

      // show popup
      this.notificationService.show({
        content: "Station is shutting down.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingShutdownStation = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}shutdownStation >> error = ${error}`);
      this.loadingShutdownStation = false;
    }
  }

  async getDateTime() {
    try {
      // show loading icon
      this.loadingGetDateTime = true;

      // submit
      const response = await this.portalogicService.getDateTime();
      if (this.debug) {
        this.logger.debug(`${this.logID}getDateTime >> response = ${JSON.stringify(response)}`);
      }

      // show popup
      this.notificationService.show({
        content: response.data,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 5000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingGetDateTime = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}getDateTime >> error = ${error}`);
      this.notificationService.show({
        content: error.toString(),
        closable: true,
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "error", icon: false },  // none, success, error, warning, info
        hideAfter: 10000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      this.loadingGetDateTime = false;
    }
  }

  async enableBypassMode() {
    try {
      // show loading icon
      this.loadingEnableBypassMode = true;

      // submit
      this.socketService.sendEvent(Events.ENABLE_BYPASS_MODE);

      // show popup
      this.notificationService.show({
        content: "Bypass Mode Enabled.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingEnableBypassMode = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}enableBypassMode >> error = ${error}`);
      this.loadingEnableBypassMode = false;
    }
  }

  async disableBypassMode() {
    try {
      // show loading icon
      this.loadingDisableBypassMode = true;

      // submit
      this.socketService.sendEvent(Events.DISABLE_BYPASS_MODE);

      // show popup
      this.notificationService.show({
        content: "Bypass Mode Disabled.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "success", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });

      // hide loading icon
      this.loadingDisableBypassMode = false;
    } catch (error: any) {
      this.logger.error(`${this.logID}disableBypassMode >> error = ${error}`);
      this.loadingDisableBypassMode = false;
    }
  }

  // other

  private validateNetwork(): boolean {
    const bridgeGatewayUsed: boolean = this.BridgeForm.controls["gateway"].value.length ? true : false;
    const eth0GatewayUsed: boolean = this.Eth0Form.controls["gateway"].value.length ? true : false;
    const eth1GatewayUsed: boolean = this.Eth1Form.controls["gateway"].value.length ? true : false;
    const wifiGatewayUsed: boolean = this.WiFiForm.controls["gateway"].value.length ? true : false;

    // check for multiple gateways
    const multipleGatewaysUsed: boolean = [bridgeGatewayUsed, eth0GatewayUsed, eth1GatewayUsed, wifiGatewayUsed].filter(Boolean).length >= 2;
    if (multipleGatewaysUsed) {
      this.notificationService.show({
        content: "Only one gateway is allowed.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "warning", icon: false },  // none, success, error, warning, info
        hideAfter: 3000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      return false;
    }

    // make sure at least one option is selected
    if (!this.bridgeEnabled && !this.eth0Enabled && !this.eth1Enabled) {
      this.notificationService.show({
        content: "Please enable at least one ethernet port.",
        cssClass: "notification",
        position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
        type: { style: "warning", icon: false },  // none, success, error, warning, info
        hideAfter: 4000,  // milliseconds
        animation: {
          type: "fade",
          duration: 150, // milliseconds (notif)
        },
      });
      return false;
    }

    return true;
  }

  ngOnDestroy() {
    if (this.debug) {
      this.logger.debug(`${this.logID}ngOnDestroy >> view destroyed`);
    }
    this.listener.destroy();
  }

}
