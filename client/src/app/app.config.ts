import { ApplicationConfig, APP_INITIALIZER, isDevMode, importProvidersFrom } from '@angular/core';
import { provideRouter } from '@angular/router';
import { HTTP_INTERCEPTORS, provideHttpClient } from '@angular/common/http';
import { provideAnimations } from '@angular/platform-browser/animations';

// logging
import { LoggerModule, NgxLoggerLevel } from "ngx-logger";

// Services
import { ConfigLoaderService } from "src/app/portalogic.service";
import { PreloadFactory } from "./preload-service.factory";

// progress
import { NotificationModule } from "@progress/kendo-angular-notification";

// other
import { HttpErrorInterceptor } from './http-error.interceptor';
import { routes } from './app.routes';

export const appConfig: ApplicationConfig = {
  providers: [
    provideAnimations(),
    provideHttpClient(),
    provideRouter(routes),
    importProvidersFrom(LoggerModule.forRoot({
      serverLoggingUrl: "/pal/assets/log.php",
      level: NgxLoggerLevel.DEBUG,
      serverLogLevel: isDevMode() ? NgxLoggerLevel.OFF : NgxLoggerLevel.ERROR,  // only log to server for production
      httpResponseType: "json",
      disableConsoleLogging: !isDevMode(),
    })),
    importProvidersFrom(NotificationModule),  // needed for services to show notifications
    {
      provide: APP_INITIALIZER, // <https://angular.io/api/core/APP_INITIALIZER#example-with-standalone-application>
      deps: [
        ConfigLoaderService
      ],
      multi: true,
      useFactory: PreloadFactory
    },
    {
      provide: HTTP_INTERCEPTORS,
      useClass: HttpErrorInterceptor,
      multi: true
    }
  ]
};
