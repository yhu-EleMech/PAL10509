#!/bin/bash

cd /home/elemech/Documents/pal/rest
source rest/bin/activate
exec uvicorn portalogic:app --reload --host 0.0.0.0 --port 8080