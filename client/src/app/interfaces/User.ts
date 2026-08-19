import { ManifestPickupIntf } from "./ManifestPickupIntf";
import { WasteGeneratorIntf } from "./WasteGeneratorIntf";

export interface User {
  // account
  readonly accessNumber: string,
  readonly accountStatus: number,
  readonly accountNumber: number,
  readonly accountType: number, // 1: bill pay, 2: credit pay, 3: pre-pay
  readonly accountBalance: number,  // used instead of capacityBalance without trucks
  readonly capacityBalance: number,
  readonly accessPIN: number,
  readonly accessCodeID: number,
  readonly debitAccount: boolean
  // trucks
  readonly truckNumber: number,
  readonly truckActive: boolean
  readonly truckCapacity: number,
  readonly truckSpare1: string,
  // volume limits
  readonly customerVolLimitEnabled: boolean
  readonly customerVolLimit: number,
  readonly stationVolLimitEnabled: boolean,
  readonly stationVolLimit: number,
  // Other
  readonly sampleVolumeLevel: number,
  readonly defaultProductType: number,
  // Transaction
  "fillPointNum": number,
  "requestedVolume": number,
  "productTypeID": number,
  "subProductTypeID": number,
  "manifestNumber": string,
  "spare1": number,
  "spare2": number,
  "spare3": number,
  "spare4": number,
  "spare5": number,
  "spare9": number,
  "spare12": string,
  "spare13": string,
  "spare14": string,
  "flowStarted": boolean,
  // pickup
  "pickupAddress": string,
  "pickupCity": string,
  "pickupVolume": number,
  "manifestPickups": Array<ManifestPickupIntf>,
  "editPickup": boolean,
  "editPickupIdx": number,
}
