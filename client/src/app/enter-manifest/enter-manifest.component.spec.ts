import { ComponentFixture, TestBed } from '@angular/core/testing';

import { EnterManifestComponent } from './enter-manifest.component';

describe('EnterManifestComponent', () => {
  let component: EnterManifestComponent;
  let fixture: ComponentFixture<EnterManifestComponent>;

  beforeEach(async () => {
    await TestBed.configureTestingModule({
      declarations: [ EnterManifestComponent ]
    })
    .compileComponents();
  });

  beforeEach(() => {
    fixture = TestBed.createComponent(EnterManifestComponent);
    component = fixture.componentInstance;
    fixture.detectChanges();
  });

  it('should create', () => {
    expect(component).toBeTruthy();
  });
});
