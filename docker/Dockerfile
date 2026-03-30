# Dockerfile for C++
FROM alpine:latest AS build
RUN apk add --no-cache g++ cmake make postgresql-dev
WORKDIR /app
COPY . .
RUN cmake . && make

FROM alpine:latest
RUN apk add --no-cache libstdc++ postgresql-libs
WORKDIR /app
COPY --from=build /app/server .
EXPOSE 8080
CMD ["./server"]
