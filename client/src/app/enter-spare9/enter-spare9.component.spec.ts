import { ComponentFixture, TestBed } from '@angular/core/testing';

import { EnterSpare9Component } from './enter-spare9.component';

describe('EnterSpare9Component', () => {
  let component: EnterSpare9Component;
  let fixture: ComponentFixture<EnterSpare9Component>;

  beforeEach(async () => {
    await TestBed.configureTestingModule({
      declarations: [ EnterSpare9Component ]
    })
    .compileComponents();
  });

  beforeEach(() => {
    fixture = TestBed.createComponent(EnterSpare9Component);
    component = fixture.componentInstance;
    fixture.detectChanges();
  });

  it('should create', () => {
    expect(component).toBeTruthy();
  });
});
