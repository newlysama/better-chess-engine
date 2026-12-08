# Web interface image for better-chess-engine.
#
# Multi-stage build:
#   1. "build" builds the static files (pnpm build)
#   2. nginx serves them, and proxies /ws to the game server
#
# Usually managed through docker compose (see ../docker-compose.yml):
#
#   docker compose up -d --build
#
# The game server is reached at http://server:8080 (the compose service name):
# set CHESS_SERVER to use another address.

#------------------------------#
#            BUILD             #
#------------------------------#
FROM node:22-alpine AS build

WORKDIR /app

RUN corepack enable

COPY package.json pnpm-lock.yaml ./
RUN COREPACK_ENABLE_DOWNLOAD_PROMPT=0 pnpm install --frozen-lockfile

COPY . .
RUN pnpm build

#------------------------------#
#           RUNTIME            #
#------------------------------#
FROM nginx:1.27-alpine

ENV CHESS_SERVER=http://server:8080

# nginx fills in ${CHESS_SERVER} when the container starts
COPY nginx.conf.template /etc/nginx/templates/default.conf.template
COPY --from=build /app/dist /usr/share/nginx/html

EXPOSE 80
