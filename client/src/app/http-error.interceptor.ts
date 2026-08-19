import { Injectable } from "@angular/core";
import {
  HttpRequest,
  HttpHandler,
  HttpEvent,
  HttpInterceptor,
  HttpResponse,
  HttpErrorResponse,
} from "@angular/common/http";

// rxjs
import { Observable, throwError } from "rxjs";
import { retry, RetryConfig, catchError } from "rxjs/operators";

// services
import { NotificationService } from "@progress/kendo-angular-notification";

// other
import { NGXLogger } from 'ngx-logger';

@Injectable()
export class HttpErrorInterceptor implements HttpInterceptor {
  private logID: string = "HttpErrorInterceptor.";
  retryConfig: RetryConfig = {
    delay: 3000,
  };

  constructor(
    private notificationService: NotificationService,
    private logger: NGXLogger,  // trace, debug, info, log, warn, error, fatal
  ) { }

  intercept(request: HttpRequest<any>, next: HttpHandler): Observable<HttpEvent<any>> {
    return next.handle(request)
      .pipe(
        catchError((error: HttpErrorResponse) => {
          // get error message
          let errorMessage = "";
          if (error.error instanceof ErrorEvent) {  // client-side error
            errorMessage = `Error: ${error.error.message}`;
          } else {  // server-side error
            errorMessage = `Error Code: ${error.status}; Message: ${error.message}`;
          }

          // log error
          this.logger.error(`${this.logID}intercept >> HTTP error >> ${errorMessage}`);

          // show popup
          this.notificationService.show({
            content: errorMessage,
            cssClass: "notificationErrorFiveInchScreen",
            position: { horizontal: "center", vertical: "top" },  // left/center/right, top/bottom
            type: { style: "error", icon: false },  // none, success, error, warning, info
            hideAfter: 10000,  // milliseconds
            animation: {
              type: "fade",
              duration: 150, // milliseconds (notif)
            },
          });

          // return
          return throwError(() => new Error(errorMessage))
        }),
        retry(this.retryConfig)
      )
  }
}
