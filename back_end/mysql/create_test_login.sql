use PortALogic5;

INSERT INTO Ticket
(
    `TicketNumber`,
    `passcode`,
    `StationID`,
    `cardtype`,
    `ActivateDate`,
    `fkCustomer`,
    `ProductTypeID`,
    `DebitAccountInd`,
    `BalanceDeactivateInd`,
    `CapacityBalance`,
    `activeInd`,
    `LowBalance`,
    `incloud`
)
VALUES
(
    123456, -- TicketNumber
    1111,	-- passcode
    1,	-- StationID
    1,	-- cardtype
    Now(),	-- ActivateDate
    1,	-- fkCustomer
    1,	-- ProductTypeID
    0,	-- DebitAccountInd
    0,	-- BalanceDeactivateInd
    0,	-- CapacityBalance
    1,	-- activeInd
    0,	-- LowBalance
    1	-- incloud
);

INSERT INTO Customer
(
    `pkCustomer`,
    `Name`,
    `Address`,
    `City`,
    `State`,
    `Zip`,
    `PhoneNumber`,
    `PIN`,
    `FacilityCode`,
    `userdef1`,
    `userdef2`,
    `DeleteInd`,
    `DiscountRate`
)
VALUES
(
    1,	-- pkCustomer
    'Nathaniel Curtis',	-- Name
    '3496 Oakridge Lane',	-- Address
    'Dallas',	-- City
    'TX',	-- State
    '75247',	-- Zip
    '469-844-4687',	-- PhoneNumber
    '1111',	-- PIN
    0,	-- FacilityCode
    '',	-- userdef1
    '',	-- userdef2
    0,	-- DeleteInd
    0	-- DiscountRate
);

INSERT INTO AccessCode
(
    `AccessCodeID`,
    `fkCustomer`,
    `AccessType`,
    `AccessNumber`,
    `Codes`,
    `ActiveInd`,
    `PIN`,
    `LastUsed`
)
VALUES
(
    1, 	-- AccessCodeID
    1, 	-- fkCustomer
    1, 	-- AccessType
    '1', 	-- AccessNumber
    '1', 	-- Codes
    1, 	-- ActiveInd
    1111, 	-- PIN
    Now() 	-- LastUsed
);

INSERT INTO Truck
(
    `pkTruck`,
    `fkCustomer`,
    `TruckNumber`,
    `PIN`,
    `Capacity`,
    `ActiveInd`,
    `SampleNextLoad`,
    `DefaultProductType`,
    `BillByCapacityInd`,
    `TareWeight`,
    `AccessCodeID`,
    `DeleteInd`,
    `Spare1`
)
VALUES
(
    1,	-- pkTruck
    1,	-- fkCustomer
    1,	-- TruckNumber
    1111,	-- PIN
    1000,	-- Capacity
    1,	-- ActiveInd
    0,	-- SampleNextLoad
    1,	-- DefaultProductType
    0,	-- BillByCapacityInd
    0,	-- TareWeight
    1,	-- AccessCodeID
    0,	-- DeleteInd
    ''	-- Spare1
);

INSERT INTO ProductType
(
    `ProductTypeID`,
    `Description`,
    `CostPerUnit`,
    `WType`,
    `SubType`,
    `BillPer1000`,
    `BillPer100`,
    `DeleteInd`
)
VALUES
(
    1,	-- ProductTypeID
    'Test',	-- Description
    20,	-- CostPerUnit
    1,	-- WType
    1,	-- SubType
    0,	-- BillPer1000
    0,	-- BillPer100
    0	-- DeleteInd
);
