import { ComponentFixture, TestBed } from '@angular/core/testing';

import { ConfirmPickupsComponent } from './confirm-pickups.component';

describe('ConfirmPickupsComponent', () => {
  let component: ConfirmPickupsComponent;
  let fixture: ComponentFixture<ConfirmPickupsComponent>;

  beforeEach(async () => {
    await TestBed.configureTestingModule({
      declarations: [ ConfirmPickupsComponent ]
    })
    .compileComponents();
  });

  beforeEach(() => {
    fixture = TestBed.createComponent(ConfirmPickupsComponent);
    component = fixture.componentInstance;
    fixture.detectChanges();
  });

  it('should create', () => {
    expect(component).toBeTruthy();
  });
});
