import { async, ComponentFixture, TestBed } from '@angular/core/testing';

import { EnterAccessNumberComponent } from './enter-access-number.component';

describe('EnterAccessNumberComponent', () => {
  let component: EnterAccessNumberComponent;
  let fixture: ComponentFixture<EnterAccessNumberComponent>;

  beforeEach(async(() => {
    TestBed.configureTestingModule({
      declarations: [ EnterAccessNumberComponent ]
    })
    .compileComponents();
  }));

  beforeEach(() => {
    fixture = TestBed.createComponent(EnterAccessNumberComponent);
    component = fixture.componentInstance;
    fixture.detectChanges();
  });

  it('should create', () => {
    expect(component).toBeTruthy();
  });
});
