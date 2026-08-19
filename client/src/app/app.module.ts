import { BrowserModule } from "@angular/platform-browser";
import { NgModule } from "@angular/core";

// Angular
import { AppComponent } from "./app.component";
import { AppRoutingModule } from "./app-routing.module";
import { BrowserAnimationsModule } from "@angular/platform-browser/animations";
import { HttpClientModule, HTTP_INTERCEPTORS } from '@angular/common/http';

// Progress
import { ButtonsModule } from "@progress/kendo-angular-buttons";
import { DropDownsModule } from "@progress/kendo-angular-dropdowns";
import { InputsModule } from "@progress/kendo-angular-inputs";
import { ProgressBarModule } from '@progress/kendo-angular-progressbar';
import { IntlModule } from '@progress/kendo-angular-intl';
import { NotificationModule } from "@progress/kendo-angular-notification";
import { RippleModule } from '@progress/kendo-angular-ripple';
import { LayoutModule } from '@progress/kendo-angular-layout';
import { IndicatorsModule } from '@progress/kendo-angular-indicators';

// Forms
import { FormsModule, ReactiveFormsModule } from '@angular/forms';

// Other
import { FontAwesomeModule } from "@fortawesome/angular-fontawesome";
import { LoggerModule, NgxLoggerLevel } from "ngx-logger";
import { HttpErrorInterceptor } from './http-error.interceptor';
import { environment } from "../environments/environment";

// Components
import { PageNotFoundComponent } from "./page-not-found/page-not-found.component";
import { HomeComponent } from "./home/home.component";
import { EnterAccessNumberComponent } from "./enter-access-number/enter-access-number.component";
import { EnterPinComponent } from "./enter-pin/enter-pin.component";
import { AccountVolumeComponent } from "./account-volume/account-volume.component";
import { EnterVolumeComponent } from "./enter-volume/enter-volume.component";
import { ProductTypeComponent } from "./product-type/product-type.component";
import { DispensingComponent } from "./dispensing/dispensing.component";
import { ThankYouComponent } from "./thank-you/thank-you.component";
import { ClosedComponent } from "./closed/closed.component";
import { FaultComponent } from "./fault/fault.component";
import { ConfirmComponent } from './confirm/confirm.component';
import { EnterManifestComponent } from './enter-manifest/enter-manifest.component';
import { EnterSpare9Component } from './enter-spare9/enter-spare9.component';
import { AddPickupComponent } from './pickups/add-pickup/add-pickup.component';
import { ConfirmPickupsComponent } from './pickups/confirm-pickups/confirm-pickups.component';
import { FieldEntryComponent } from './field-entry/field-entry.component';
import { NetworkComponent } from './network/network.component';
import { ReceiptComponent } from './receipt/receipt.component';
import { PleaseWaitComponent } from './please-wait/please-wait.component';
import { SelectLangComponent } from './select-lang/select-lang.component';
import { EnterSpare12Component } from './enter-spare12/enter-spare12.component';
import { EnterSpare13Component } from './enter-spare13/enter-spare13.component';
import { EnterSpare14Component } from './enter-spare14/enter-spare14.component';
import { ConfirmDispensingComponent } from './confirm-dispensing/confirm-dispensing.component';
import { SelectSingleWasteGenComponent } from './pickups/select-single-waste-gen/select-single-waste-gen.component';
import { ConfirmSingleWasteGenComponent } from './pickups/confirm-single-waste-gen/confirm-single-waste-gen.component';
import { AddWgPickupComponent } from './pickups/add-wg-pickup/add-wg-pickup.component';
import { EnterWgVolumeComponent } from './pickups/enter-wg-volume/enter-wg-volume.component';
import { TreeViewModule } from '@progress/kendo-angular-treeview';
import { EnterSpare1Component } from './enter-spare1/enter-spare1.component';
import { EnterSpare2Component } from './enter-spare2/enter-spare2.component';
import { EnterSpare3Component } from './enter-spare3/enter-spare3.component';
import { EnterSpare4Component } from './enter-spare4/enter-spare4.component';
import { EnterSpare5Component } from './enter-spare5/enter-spare5.component';
import { TankFlushComponent } from './tank-flush/tank-flush.component';
import { CountdownComponent } from './countdown/countdown.component';
import { CreditCardComponent } from './credit-card/credit-card.component';
import { PaymentTypeComponent } from './payment-type/payment-type.component';

@NgModule({
  declarations: [
    AppComponent,
    PageNotFoundComponent,
    HomeComponent,
    EnterAccessNumberComponent,
    EnterPinComponent,
    AccountVolumeComponent,
    EnterVolumeComponent,
    ProductTypeComponent,
    DispensingComponent,
    ThankYouComponent,
    ClosedComponent,
    FaultComponent,
    ConfirmComponent,
    EnterManifestComponent,
    EnterSpare9Component,
    AddPickupComponent,
    ConfirmPickupsComponent,
    FieldEntryComponent,
    NetworkComponent,
    ReceiptComponent,
    PleaseWaitComponent,
    SelectLangComponent,
    EnterSpare12Component,
    EnterSpare13Component,
    EnterSpare14Component,
    ConfirmDispensingComponent,
    SelectSingleWasteGenComponent,
    ConfirmSingleWasteGenComponent,
    AddWgPickupComponent,
    EnterWgVolumeComponent,
    EnterSpare1Component,
    EnterSpare2Component,
    EnterSpare3Component,
    EnterSpare4Component,
    EnterSpare5Component,
    TankFlushComponent,
    CountdownComponent,
    CreditCardComponent,
    PaymentTypeComponent,
  ],
  imports: [
    // General
    HttpClientModule,
    BrowserModule,
    AppRoutingModule,
    BrowserAnimationsModule,
    FontAwesomeModule,
    LoggerModule.forRoot({
      serverLoggingUrl: "/pal/assets/log.php",
      level: NgxLoggerLevel.DEBUG,
      serverLogLevel: environment.production ? NgxLoggerLevel.DEBUG : NgxLoggerLevel.OFF,  // only log to server for production
      httpResponseType: "json",
      disableConsoleLogging: environment.production,
    }),
    IntlModule,

    // Forms
    FormsModule,
    ReactiveFormsModule,

    // Progress
    ButtonsModule,
    DropDownsModule,
    InputsModule,
    NotificationModule,
    ProgressBarModule,
    RippleModule,
    LayoutModule,
    TreeViewModule,
    IndicatorsModule,
    // LayoutModule,
  ],
  providers: [
    {
      provide: HTTP_INTERCEPTORS,
      useClass: HttpErrorInterceptor,
      multi: true
    }
  ],
  bootstrap: [AppComponent]
})
export class AppModule { }
