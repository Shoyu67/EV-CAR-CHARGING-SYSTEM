FROM gcc:12-bookworm AS build
WORKDIR /app
COPY client.c .
RUN gcc -Wall -Wextra -O2 client.c -o client

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/client .
CMD ["./client"]