import { NgModule } from "@angular/core";
import { Routes, RouterModule } from "@angular/router";

// authentication guards
import { AuthGuard } from './auth.guard';
import { AdminAuthGuard } from './admin-auth.guard';

import { HomeComponent } from "./home/home.component";
import { PageNotFoundComponent } from "./page-not-found/page-not-found.component";
import { EnterPinComponent } from "./enter-pin/enter-pin.component";
import { EnterAccessNumberComponent } from "./enter-access-number/enter-access-number.component";
import { AccountVolumeComponent } from './account-volume/account-volume.component';
import { EnterVolumeComponent } from './enter-volume/enter-volume.component';
import { ProductTypeComponent } from './product-type/product-type.component';
import { DispensingComponent } from './dispensing/dispensing.component';
import { ThankYouComponent } from './thank-you/thank-you.component';
import { ClosedComponent } from './closed/closed.component';
import { FaultComponent } from './fault/fault.component';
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
import { EnterSpare1Component } from './enter-spare1/enter-spare1.component';
import { EnterSpare2Component } from './enter-spare2/enter-spare2.component';
import { EnterSpare3Component } from './enter-spare3/enter-spare3.component';
import { EnterSpare4Component } from './enter-spare4/enter-spare4.component';
import { EnterSpare5Component } from './enter-spare5/enter-spare5.component';
import { TankFlushComponent } from './tank-flush/tank-flush.component';
import { CountdownComponent } from './countdown/countdown.component';
import { CreditCardComponent } from './credit-card/credit-card.component';
import { PaymentTypeComponent } from "./payment-type/payment-type.component";

const routes: Routes = [
  { path: "", redirectTo: "/home", pathMatch: "full" },

  // not logged in
  { path: "home", component: HomeComponent },
  { path: "select-lang", component: SelectLangComponent },
  { path: "enter-access-number", component: EnterAccessNumberComponent },
  { path: "enter-pin", component: EnterPinComponent },
  { path: "field-entry", component: FieldEntryComponent },
  { path: "credit-card", component: CreditCardComponent},
  { path: "payment-type", component: PaymentTypeComponent},

  // logged in
  { path: "account-volume", component: AccountVolumeComponent, canActivate: [AuthGuard] },
  { path: "enter-volume", component: EnterVolumeComponent, canActivate: [AuthGuard] },
  { path: "enter-manifest", component: EnterManifestComponent, canActivate: [AuthGuard] },
  { path: "enter-spare9", component: EnterSpare9Component, canActivate: [AuthGuard] },
  { path: "product-type", component: ProductTypeComponent, canActivate: [AuthGuard] },
  { path: "dispensing", component: DispensingComponent, canActivate: [AuthGuard] },
  { path: "receipt", component: ReceiptComponent, canActivate: [AuthGuard] },
  { path: "confirm", component: ConfirmComponent, canActivate: [AuthGuard] },
  { path: "add-pickup", component: AddPickupComponent, canActivate: [AuthGuard] },
  { path: "add-wg-pickup", component: AddWgPickupComponent, canActivate: [AuthGuard] },
  { path: "add-wg-pickup/:wgn", component: AddWgPickupComponent, canActivate: [AuthGuard] },
  { path: "enter-wg-volume", component: EnterWgVolumeComponent, canActivate: [AuthGuard] },
  { path: "enter-wg-volume/:wgn", component: EnterWgVolumeComponent, canActivate: [AuthGuard] },
  { path: "confirm-pickups", component: ConfirmPickupsComponent, canActivate: [AuthGuard] },
  { path: "please-wait/:scaleRecordsCount", component: PleaseWaitComponent, canActivate: [AuthGuard] },
  { path: "enter-spare12", component: EnterSpare12Component, canActivate: [AuthGuard] },
  { path: "enter-spare13", component: EnterSpare13Component, canActivate: [AuthGuard] },
  { path: "enter-spare14", component: EnterSpare14Component, canActivate: [AuthGuard] },
  { path: "confirm-dispensing", component: ConfirmDispensingComponent, canActivate: [AuthGuard] },
  { path: "select-single-waste-gen", component: SelectSingleWasteGenComponent, canActivate: [AuthGuard] },
  { path: "confirm-single-waste-gen", component: ConfirmSingleWasteGenComponent, canActivate: [AuthGuard] },
  { path: "enter-spare1", component: EnterSpare1Component, canActivate: [AuthGuard] },
  { path: "enter-spare2", component: EnterSpare2Component, canActivate: [AuthGuard] },
  { path: "enter-spare3", component: EnterSpare3Component, canActivate: [AuthGuard] },
  { path: "enter-spare4", component: EnterSpare4Component, canActivate: [AuthGuard] },
  { path: "enter-spare5", component: EnterSpare5Component, canActivate: [AuthGuard] },
  { path: "tank-flush", component: TankFlushComponent, canActivate: [AuthGuard] },
  { path: "countdown", component: CountdownComponent, canActivate: [AuthGuard] },

  // status
  { path: "closed", component: ClosedComponent },
  { path: "fault/:msg", component: FaultComponent },
  { path: "thank-you/:receipt", component: ThankYouComponent },
  { path: "thank-you/:receipt/:custom_msg", component: ThankYouComponent },

  // administrator
  { path: "network", component: NetworkComponent, canActivate: [AdminAuthGuard] },

  // catch all (keep this last)
  { path: "**", component: PageNotFoundComponent },
];
@NgModule({
  imports: [RouterModule.forRoot(routes)],
  exports: [RouterModule]
})
export class AppRoutingModule { }
