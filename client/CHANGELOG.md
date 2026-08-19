# Portalogic Client Changelog

## 1.6.0 (8/8/2023) - ELEMISC1 - Wisconsin trade show FS-10

- test code for water station using 5" and 10" touchscreen
- remove unused `.spec.ts` files

## 1.5.1 (7/31/2023) - ELE5846 - Plano, IL

- replace `mdb-angular-ui-kit` with `bootstrap`

## 1.5.0 (6/2/2023) - PAL9094 - Orange County, CA

- add black list logic to keep out certain access numbers
- add `tank-flush` and `countdown` screens
- in file `interfaces/config.ts` add `clearSamplerBottlesCode`, `tankFlushTime`, `tankFlushScreenUsed`, `checkBlackListUsed`
- add `RESET_SAMPLER`, `ENABLE_BYPASS_MODE`, `DISABLE_BYPASS_MODE` websocket events
- in file `tsconfig.json` use `esnext`
- in classes, set `config` and `user` to `undefined` initially

## 1.4.9 (5/8/2023) - ELE5738 - Anne Arundel, MD (enter 5 tickets on 5" screen)

- update packages (Angular 16)
- in file `TransStartedIntf.ts` add `spare1`, `spare2`, `spare3`, `spare4`, `spare5`
- add components to enter order spares 1-5
- edit confirm screen for 5 tickets
- make `product-type` component `dropdownlist` `readonly` because selecting a value through touch does not work

## 1.4.8 (3/2/2023) - PAL9222 - Wausau, WI

- add `autoFlowEnd` functionality (automatically end the transaction after it automatically starts)

## 1.4.7 (1/30/2023) - ELE5350 - Pima County, AZ

- in file `home.component.ts`, if `enterPINscreenUsed` and `selectProductTypeScreenUsed` are both `false`, also get `subProductTypeID` for `user` when the transaction is started
- in `network` and `field-entry` components, add MAC Address fields

## 1.4.6 (1/19/2023) - EVC8365 - Altoona, PA - site testing

- add receipt print button to home screen
- add websocket event `PRINT_LAST_TRUCK_RECEIPT`
- add new config parameter `homeScreenStartPrintUsed`

## 1.4.5 (1/6/2023) - PAL9146 - Groveland, FL

- in `network` component, add commands tab that has reboot, shutdown, reset sampler, and get date/time

## 9/2/2022

- update Enviro-Care logo to SAVECO

## 1.4.4 (8/22/2022) - PAL7272 - Occidental County, CA - R9372

- *Bug*: in `network` component, was missing `ntpServer` from General settings

## 1.4.3 (8/2/2022)

- update packages
- updates for `portalogic.py` REST changes (use POST requests and FastAPI)

## 1.4.2 (7/19/2022)

- *Bug*: in file `portalogic.service.ts`, class `AuthService`, function `getConfig`, `inactivityTimerSettings` was using a hard coded `idleTimeoutTime` of 10 seconds for testing instead of `screenInactivityLogOffTime` converted to minutes

## 1.4.1 (7/5/2022) - troubleshooting issues with PAL6947 - Johnson County, KS

- *Bug*: remove `canActivate: [AuthGuard]` from `thank-you` routes
  - navigation to this screen was being blocked from `dispensing` because the user is logged out

## 1.4.0 (6/22/2022)

- **OS Update:** Update OS to Ubuntu 22.04 LTS from 20.04 LTS
- remove duplicate `interfaces/event.ts` (use `enum/Events.ts` instead)
- remove unused `shared` folder and files (copy and pasted from old code accidentally?)
- do not subscribe to inactivity logoff websocket event (use `inactivity-countdown-timer` package instead)
  - remove `inactivityLimitReached` and `INACTIVITY_LIMIT_REACHED`

## 1.3.15 (6/8/2022)

- *Bug*: since `listener.register_many` was running in `ngOnInit` instead of `constructor`, it is possible to press a function key repeatedly and get the browser's default action to trigger, opening a new tab for F1 for example
- *Bug*: fix missing calls to `listener.destroy()` and `keyboard.destroy()`
- use `setInterval` to focus on input for remaining screens that use it

## 1.3.14 (5/26/2022) - LAK3463 - Nantucket, MA

- *Bug*: in file `home.component.html` function `submit`, `break` was skipped if `enterPINscreenUsed` was `true`
- *Bug*: when focusing on an input for keypad, use a `setInterval` and `clearInterval` once it has focused (would not focus on first try on slow Hamsing, so try repeatedly)

## 1.3.13 (5/10/2022) - PAL8889 - Liberal, KS

- `home.component.html`
  - show text for `config.rfidCardsUsed`

## 1.3.12 (5/5/2022) - PAL6908 - Manhattan, KS (R10878)

- in `enter-access-number.component.ts` handle case when `enterPINscreenUsed` is `false`
- *Bug*: in `portalogic.service.ts` class `SocketService` function `connect`, use `pipe` and `retry` to automatically reconnect a closed websocket connection
- remove events `flow_paused` and `restart_flow`
- add event `water_stop_pressed`
- test code with touchscreen and x301 WebRelay

## 1.3.11 (4/13/2022) - ELE6217 - Green Bay, WI

- `home.component.ts`
  - allow PIN screen to be skipped

## 1.3.10 (4/7/2022) - EVC8551 - Georgetown, KY

- *Bug*: in file `fault.component.ts`, automatically log user out in `ngAfterViewInit` and not in `stationRecovered` websocket subscription
  - double logout caused receipt to be blank because `reset_user` was called after order was inserted

## 1.3.9 (3/31/2022) - PAL8856 - Western Grease Recycling LLC, ID

- update `kendo-ui-license.txt`
- update packages
  - update websocket subscribe to use `next`, `error`, and `complete`
- *Bug*: in file `dispensing.component.ts` remove websocket subscription for `inactivityLimitReached`, `noFLowLogOff`, `transTimeLimit`, `lowPh`, and `highPh` and only subscribe to them on `receipt.component.ts` and in the subscription, only logout after 1 second
  - in `dispensing.component.ts`, `transComplete` would trigger before other faults, changing screen to receipt, which would logout immediately before destructor ran on `listener`, causing extra receipts to print whenever F1 (Start) was pressed
- in each component, log that it started in the `constructor`

## 1.3.8 (3/11/2022) - PAL8742 - New Town, ND (startup on site)

- *Bug*: in file `http-error.interceptor.ts` function `intercept`, change `retry(1)` to a continuous retry with `RetryConfig`
- `portalogic_sp.sql` version 1.16
  - *Bug*: fix stored procedure `UpdateOrInsertTruck`, had extra column for `CardNumber`

## 1.3.7 (2/24/2022) - PAL8836 - Pinellas County, FL

- update packages
  - `KeyboardLayoutObject` is no longer exported by the `simple-keyboard` package, so use type `any`
  - use `firstValueFrom` from package `rxjs` instead of obsolete `toPromise`

## 1.3.6 (2/4/2022) - ELE6217 - Green Bay, WI

- correctly handle screen sequence and styling if `enterVolumeScreenUsed` and `flowMeterUsed` are `true` on a 5" screen

## 1.3.5 (1/24/2022) - HBR4282 - Niagara, ON

- update screens: `enter-access-number`, `enter-manifest`, `product-type`
- add screens: `pickups/add-wg-pickup`, `pickups/enter-wg-volume`
- use string interpolation for logging with `logID`

## 1.3.4 (1/12/2022) - PAL6947 - Johnson County, KS

- *Bug*: `enter-access-number.component.ts` function `submit`, do not call `this.keyboard.clearInput();` unless `config.keypadUsed` is `false`

## 1.3.3 (1/4/2022) - PAL6756 - HBR3690 - Bakersfield, CA

- update Angular from version 12 to 13
- *Bug*: `enter-pin.component.ts` function `submit`, do not call `this.keyboard.clearInput();` unless `config.keypadUsed` is `false`

## 1.3.2 (12/20/2021) - PAL6756 - Lowell, MA (6.2.0.4 Upgrade)

- add `select-single-waste-gen` component and test with `update_fog`
- add alarm listeners to the `receipt` component to skip the yes/no question

## 1.3.1 (12/13/2021) - PAL8674 - Barnstable, MA

- focus on input with a delay within `ngOnInit` instead of in `ngAfterViewInit` because `config` is not set yet

## 1.3.0 (12/13/2021) - PAL8742 - New Town, ND

- **Major**: Portalogic 6.2.0.4
- update dual transaction capability
- add Spanish text
- in interface `Config` add  `showSpanishTextUsed`, `selectLanguageScreenUsed`, `keypadUsed`, `enterSpare12ScreenUsed`, `enterSpare13ScreenUsed`, `enterSpare14ScreenUsed`, `confirmDispensingScreenUsed`
- add `select-lang` screen (#101)
- remove `[className]=` differentiation for screen sizes, use a parent `div` with `fiveInchScreenUsed` or `tenInchScreenUsed` instead
- remove unused `loading` variable
- add `truckSpare1` to `User` interface
- add `ValidateAccountIntf.ts`
- remove redundant screen `requested-volume`
- add `spare12`, `spare13`, `spare14` to `TransStartedIntf`
- seperate user/transaction sequence events into their own number

## 1.2.5 (11/9/2021) - ELE4863 - La Conner, WA

- `closed.component.ts`
  - allow admin login

## 1.2.4 (10/20/2021) - EVC8631 - Gunnison, CO

- `network.component.html`
  - surround `k-textbox` with a black border so that it is easier to see
- `field-entry.component.html`
  - STOP button returns to previous screen instead of logging out
- `fault.component.ts`
  - function `ngAfterViewInit` add `setTimeout` for `authService.logout` to avoid resetting the user/trans before the receipt prints

## 1.2.3 (9/21/2021)

- add Kendo UI license for Angular packages
- `network.component`
  - *Bug*: use tabstrip to keep content on one page (scrolling no longer works on updated version of OpenKiosk)
- `fault.component.ts`
  - in `stationRecovered$` event, add a timeout for logging out if flow was started
- add `flowStarted` to `User` interface and set it in `dispensing.component.ts` --> `startDispensing`
- `portalogic.service.ts`
  - set a blank `user` in constructor

## 1.2.2 (9/20/2021) - HBR6416 - Mobile, AL

- `home.component.ts`
  - if `enterPINscreenUsed` is `false`, go straight to `dispensing` screen
  - add text in template `Scan card to begin` if `rfidCardsUsed` is `true`
- `Config.ts`
  - add `rfidCardsUsed`
- `auth.guard.ts`
  - log route if it is blocked (helps in troubleshooting production)

## 1.2.1 (9/14/2021) - MSE8595 - Crowsnest Pass, AB

- `enter-access-number.component.ts`
  - *Bug*: `maxLoginAttempts` was not being set from `config`
- `thank-you.component.ts`
  - correctly parse `string` type of `receiptChosen` in route parameters to `boolean`
- OpenKiosk version updated from `68.3.0` to `91.1.0`

## 1.2.0 (8/30/2021) - EVC8365 - Altoona, PA

- **Major**: Portalogic 6.2.0.3
- update Angular from version 11 to 12
- use `mdb-angular-ui-kit` instead of `ng-uikit-pro-standard`
- use `config` object in classes without getting individual properties
- in interface file `event.ts` add `GET_SCALE_WEIGHT`
- in interface file `Config.ts` remove `dumpStation` adn `fillStation`, use `StationTypes` instead

## 1.1.9 (6/29/2021) - EVC6913 - Beckley, WV

- show a popup for inactivity limit reached
- `portalogic.py` version 1.18
  - make function `delayed_reboot` call the `reboot` command instead of the `reboot.sh` shell script

## 1.1.8 (6/18/2021) - MSE8285 - Sault Ste Marie, ON

- in file `dispensing.component.ts`, handle errors that will automatically send the screen back home (`NO_FLOW_LOGOFF`, `TRANSACTION_TIME_LIMIT`, `LOW_PH`, `HIGH_PH`)
- in file `portalogic.service.ts` function `logout`, add `navigate` variable to reduce code

## 1.1.7 (5/13/2021) - ELE3989 - Worton, MD

- add `receipt` screen so user can decide if they want a receipt or not
- make `debug` for each class equal to `false` for production to reduce log file sizes and clutter
- make keypresses `INFO` logs and not `DEBUG`

## 1.1.6 (4/28/2021) - PAL8480 - Brushy Creek, TX

- rename `requested-volume` to `enter-volume`
- repurpose `enter-volume` for dump stations
- in file `config.ts`
  - rename `confirmPickupsScreenUsed` to `confirmScreenUsed`
  - add columns `flowMeterUsed` and `enterVolumeScreenUsed`

## 1.1.5 (4/14/2021) - EVC8489 - Oneida County, NY

- make scrollbar bigger for `network` screen
- do not use `ngzone.run` when navigating
- *Bug*: in `field-entry.compononent.ts` the zero key was not part of the `keyboardIpAddressLayout`

## 1.1.4 (3/24/2021) - HBR6590 - Dothan, AL

- update from Angular 10 to Angular 11
- allow access to network screen from fault screen
- test `network` compoenent and fix issues

## 1.1.3 (2/23/2021)

- add `network` component to allow changing the station's network
- rename `shared` directory to `interfaces`
- remove unused `global.ts`
- add `interfaces/NetworkEntries.ts`

## 1.1.2 (2/22/2021) - HBR8441 - Warren, OH

- *Bug:* in file `product-type.component.ts` function `ngOnInit` call `this.productTypeChild.toggle();` to get DOM to update after writing a value to the dropdown
- `tsconfig.json` use `es6` instead of `esnext` to avoid problems with FireFox browser

## 1.1.1 (1/25/2021) - EVC8326 - Kansas City, KS

- add `LICENSE.txt` to `assets`
- remove unused file `server.js`

## 1.1.0 (1/21/2021) - PAL8356 - Wheaton, IL

- add screens `add-pickup`, `confirm-pickups`, and `field-entry`
- accomodate and test 10" screens with touch enabled
- in file `portalogic.service.ts`, remove obsolete `ConfigService`

## 1.0.7 (11/13/2020)

- hide popups that get spammed from websockets
  - New Fault.
  - Station Recovered.
- Do not show `Websocket error.` popup if `designerTesting` is `true`
- limit decimals from `flowUpdated$` event in `dispensing.component.ts`

## 1.0.6 (10/8/2020) - PAL8145 - Proctors Creek, VA

- **Major**: Portalogic 6.2.0.1
- update Angular 9 to 10
- *Bug:* handle F1, F2, F3, F4, F5 on every screen to prevent search box and help tab in OpenKiosk
- *Bug:* add `StationOpenClosed` to interface `Config` and handle in `home.component.ts`
- add `enter-manifest` and `enter-spare9` screens
- use `$` for `Subscription` variable names
- replace `NgxSpinnerService` with a HTML loading icon (`mdb-spinner`)
  - spinner would not hide itself properly
- remove `global.ts` (unused)
- capitalize interface files
- add `shared/ProductType.ts` interface
- in `product-type.component.html` set `valuePrimitive="true"` on `kendo-dropdownlist` to avoid console error
- use `this.ngZone.run` to navigate because of `async` navigation problems
- add express file `server.js`

## 1.0.5 (7/22/2020)

- each component uses `async ngOnInit` to get configuration and other data

## 1.0.4 (6/5/2020) - EVC8133 - Harrisonburg Rockingham, VA

- use `websocketpp` as a websocket server instead of `socket-io` with node server app
  - in `portalogic.service.ts` use `rxjs/webSocket` instead of `socket.io-client`
  - All components: subscribe to websocket events in `portalogic.service.ts` using `EventEmitter`
- in `dispensing.component.ts` show popup for `highLevel`
- handle faults and logout/close transaction better
  - do not navigate to `home` by default in `authService.logout()`
- allow proximity card login

## 1.0.3 (5/8/2020) - PAL8076 - Las Cruces, NM

- update Angular 8 to 9
- use default fill point num of 1

## 1.0.2 (2/17/2020) - PAL7990 - Comox Valley Rd, BC

- update packages
- replace notification animation type from `fade` to `slide`, increase duration from `100` ms to `150` ms
- add code to make taking screenshots easier
- use NGX Logger for server logging with `assets/log.php`
- add `http-error.interceptor.ts` to show error popups for failed HTTP requests
- adjust `home` screen to use fill points with 2 simultaneous transactions
- add `confirm` screen
- use `accountBalance` instead of `capacityBalance` when trucks are not used
- add `unitName` to `requested-volume` screen
- remove unneeded browsers for compiling

## 1.0.1 (2/14/2020) - PAL7933 - Pikeville, KY

- update packages
- make `enter-pin` use `kendo-maskedtextbox` instead of `kendo-numerictextbox` per BMG's request
  - allows user to enter PINS lower than 1000 and does not autocorrect, but limits input to 4 characters

## 1.0.0 (1/20/2020)

- this file created
