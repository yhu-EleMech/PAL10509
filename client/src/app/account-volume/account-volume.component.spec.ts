import { async, ComponentFixture, TestBed } from '@angular/core/testing';

import { AccountVolumeComponent } from './account-volume.component';

describe('AccountVolumeComponent', () => {
  let component: AccountVolumeComponent;
  let fixture: ComponentFixture<AccountVolumeComponent>;

  beforeEach(async(() => {
    TestBed.configureTestingModule({
      declarations: [ AccountVolumeComponent ]
    })
    .compileComponents();
  }));

  beforeEach(() => {
    fixture = TestBed.createComponent(AccountVolumeComponent);
    component = fixture.componentInstance;
    fixture.detectChanges();
  });

  it('should create', () => {
    expect(component).toBeTruthy();
  });
});
