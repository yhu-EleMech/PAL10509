import { async, ComponentFixture, TestBed } from '@angular/core/testing';

import { EnterVolumeComponent } from './enter-volume.component';

describe('EnterVolumeComponent', () => {
  let component: EnterVolumeComponent;
  let fixture: ComponentFixture<EnterVolumeComponent>;

  beforeEach(async(() => {
    TestBed.configureTestingModule({
      declarations: [EnterVolumeComponent]
    })
      .compileComponents();
  }));

  beforeEach(() => {
    fixture = TestBed.createComponent(EnterVolumeComponent);
    component = fixture.componentInstance;
    fixture.detectChanges();
  });

  it('should create', () => {
    expect(component).toBeTruthy();
  });
});
