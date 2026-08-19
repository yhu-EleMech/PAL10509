import { Injectable } from "@angular/core";
import { CanActivate, CanActivateChild, ActivatedRouteSnapshot, RouterStateSnapshot, Router } from "@angular/router";

// services
import { AuthService } from './portalogic.service';

// Other
import { environment } from "../environments/environment";
import { NGXLogger } from 'ngx-logger';

@Injectable({
  providedIn: "root"
})
export class AuthGuard implements CanActivate, CanActivateChild {
  private logID: string = "AuthGuard.";

  constructor(
    private authService: AuthService,
    private router: Router,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
  ) { }

  canActivate(route: ActivatedRouteSnapshot, state: RouterStateSnapshot): boolean {
    return this.checkLogin(state);
  }

  canActivateChild(
    route: ActivatedRouteSnapshot,
    state: RouterStateSnapshot): boolean {
    return this.canActivate(route, state);
  }

  checkLogin(state: RouterStateSnapshot): boolean {
    if (this.authService.userLoggedIn || !environment.production) {
      return true;
    } else {
      this.logger.warn(`${this.logID}checkLogin >> route blocked >> URL = ${state.url}`);
      this.router.navigate(["home"]);
      return false;
    }
  }
}
