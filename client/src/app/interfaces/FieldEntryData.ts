import { UserField } from "./UserField";

export interface FieldEntryData {
  userFieldTitle: string,
  userField: typeof UserField,
  userFieldType: "string" | "number" | "ipAddress" | "macAddress",
  kbMaxLength: number,
  returnRoute: string,
  currentValue: string,
}
