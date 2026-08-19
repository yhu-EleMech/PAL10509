import { TestBed } from '@angular/core/testing';

import { PortalogicService } from './portalogic.service';

describe('PortalogicService', () => {
  beforeEach(() => TestBed.configureTestingModule({}));

  it('should be created', () => {
    const service: PortalogicService = TestBed.get(PortalogicService);
    expect(service).toBeTruthy();
  });
});
