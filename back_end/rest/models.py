#!/usr/bin/python
# -*- coding: utf-8 -*-

# models used by FastAPI for POST requests

from pydantic import BaseModel
from typing import List  # needed for python 3.8 on Ubuntu 20.04 LTS


class AccessNumber(BaseModel):
    access_number: str


class AccessCodeID(BaseModel):
    access_code_id: int


class ProductTypeID(BaseModel):
    product_type_id: int


class TruckNumber(BaseModel):
    truck_number: int


class ManifestPickup(BaseModel):
    ManifestNumber: str
    TruckNumber: int
    initials: str
    WasteGeneratorID: int
    # DataValue
    Volume: int
    Address: str
    PhoneNumber: str
    City: str
    State: str
    Zip: str
    WasteGeneratorName: str
    ProductType: int
    non_wgn: bool


class UpdateFog(BaseModel):
    truck_number: int
    total_vol: int
    manifest_product_type_id: int
    manifest_cost_per_unit: int
    pickups: List[ManifestPickup]


# Linux Kiosk Admin

# region


class SetDate(BaseModel):
    ServerTime: str


class SeqEvent(BaseModel):
    seq_event: int


class SubmitBridge(BaseModel):
    mac1: str
    mac2: str
    gateway: str
    addresses: List[str]
    nameservers: List[str]


class SubmitEth(BaseModel):
    mac: str
    gateway: str
    addresses: List[str]
    nameservers: List[str]
    deleteEth: bool


class SubmitWiFi(BaseModel):
    gateway: str
    addresses: List[str]
    nameservers: List[str]
    deleteWiFi: bool
    ssid: str
    ssidPassword: str


class SubmitGeneral(BaseModel):
    controllerIPaddress: str
    readerIPaddress: str
    ntpServer: str


class SubmitStation(BaseModel):
    stationType: int
    timezoneCity: str
    stationUnit: int
    hostname: str
    stationID: int
    printer_line1: str
    printer_line2: str
    printer_line3: str
    printer_line4: str
    printer_line5: str


class UpdateVpnServerBridge(BaseModel):
    update_line: str


class UpdateStationWifi(BaseModel):
    enabled: str  # 1/0
    network_name: str
    network_password: str
    enable_bridge: str  # 1/0
    network_ap_gateway: str


class InsertTestAlarm(BaseModel):
    alarm_type: int


class SaveStartupInfo(BaseModel):
    # General
    fiveInchScreenUsed: bool
    tenInchScreenUsed: bool
    trucksUsed: bool
    designerTesting: bool
    allowedProductTypesUsed: bool
    restrictedSubTypeUsed: bool
    printerUsed: bool
    autoPrintReceipt: bool
    fillPointsUsed: bool
    floLogicUsed: bool
    rfidCardsUsed: bool
    showSpanishTextUsed: bool
    keypadUsed: bool
    # Dispensing
    autoFlowStart: bool
    flowRateUsed: bool
    flowPHused: bool
    flowConductivityUsed: bool
    flowMeterUsed: bool
    autoFlowEnd: bool
    # Pickup
    pickupAddressUsed: bool
    pickupCityUsed: bool
    pickupVolumeUsed: bool
    # Screens
    homeScreenStartUsed: bool
    homeScreenProxCardUsed: bool
    enterPINscreenUsed: bool
    selectProductTypeScreenUsed: bool
    enterManifestScreenUsed: bool
    enterSpare9ScreenUsed: bool
    enterPickupScreenUsed: bool
    confirmScreenUsed: bool
    enterVolumeScreenUsed: bool
    selectLanguageScreenUsed: bool
    enterSpare12ScreenUsed: bool
    enterSpare13ScreenUsed: bool
    enterSpare14ScreenUsed: bool
    confirmDispensingScreenUsed: bool
    selectSingleWasteGenScreenUsed: bool
    confirmSingleWasteGenScreenUsed: bool
    enterWgPickupScreenUsed: bool
    wgPickupVolumeUsed: bool
    allowedCustomersWgUsed: bool
    homeScreenStartPrintUsed: bool
    enterSpare1ScreenUsed: bool
    enterSpare2ScreenUsed: bool
    enterSpare3ScreenUsed: bool
    enterSpare4ScreenUsed: bool
    enterSpare5ScreenUsed: bool
    paymentScreenUsed: bool


class BlackListKey(BaseModel):
    pkBlackList: int


# submit config


class General(BaseModel):
    job_number: str
    accounts_used: bool
    trucks_used: bool
    manifest_pickup_used: bool
    node_app_used: bool
    black_list_used: bool
    black_list_removal_delay: int
    black_list_removal_delay_used: bool


class Screen(BaseModel):
    auto_manual_fill_screen_used: bool
    nozzle_type_screen_used: bool
    nozzle_type_string_1: str
    nozzle_type_string_2: str
    nozzle_type_string_3: str
    nozzle_type_string_4: str
    initial_nozzle_type_num: int
    initial_payment_type_num: int
    card_swipe_login: bool
    coins_used: bool
    bill_acceptor_used: bool
    key_fob_used: bool
    prox_card_used: bool


class Dispensing(BaseModel):
    flow_acc_equals_truck_capacity: bool
    flow_acc_equals_requested_volume: bool
    requested_volume_equals_truck_capacity: bool
    simulate_flow: bool
    flush_valve_used: bool


class Printer(BaseModel):
    used: bool
    debug: bool
    adv_debug: bool
    auto_print_receipt: bool
    conceal_access_number: bool
    access_number_num_show: int
    hide_flow: bool
    hide_ph: bool
    show_manifest: bool
    num_receipts: int
    conn_lost_timeout: int


class Webrelay(BaseModel):
    used: bool
    debug: bool
    adv_debug: bool
    port: int
    timeout: int
    x410_used: bool
    ups_used: bool
    input_4_alarm_used: bool
    input_4_alarm_name: str
    mcp_used: bool


class PLC(BaseModel):
    used: bool
    debug: bool
    ab_prot: int
    sampling_used: bool
    flow_ph_used: bool
    flow_cond_used: bool
    high_level_used: bool
    custom_scada_used: bool
    multi_station_plc_used: bool
    multi_station_plc_second: bool
    fill_points_used: bool
    order_spare9_used: bool
    scada_wait_timeout: int


class ModbusPLC(BaseModel):
    used: bool
    debug: bool
    adv_debug: bool
    port: int
    timeout: int


class Keypad(BaseModel):
    used: bool
    debug: bool
    type: int


class ProxCard(BaseModel):
    used: bool
    debug: bool
    non_standard_card_format: bool
    non_swipe_card: bool
    type: int


class BarcodeReader(BaseModel):
    used: bool
    debug: bool


class Eport(BaseModel):
    used: bool
    debug: bool
    card_swipe_timeout: int
    conn_lost_timeout: int
    enter_PIN_used: bool


class MO_LVK204_25(BaseModel):
    used: bool
    debug: bool
    conn_lost_timeout: int


class Sampler(BaseModel):
    used: bool
    debug: bool
    conn_lost_timeout: int
    total_num_bottles: int
    sample_vol: int


class EthSocket(BaseModel):
    used: bool
    debug: bool
    port: int
    timeout: int
    use_keep_alive: bool
    keep_alive_interval: int = 30


class SubmitConfig(BaseModel):
    general: General
    screen: Screen
    dispensing: Dispensing
    printer: Printer
    webrelay: Webrelay
    plc: PLC
    modbus_plc: ModbusPLC
    keypad: Keypad
    prox_card: ProxCard
    barcode_reader: BarcodeReader
    eport: Eport
    mo_lvk204_25: MO_LVK204_25
    sampler: Sampler
    eth_socket: EthSocket


# endregion
