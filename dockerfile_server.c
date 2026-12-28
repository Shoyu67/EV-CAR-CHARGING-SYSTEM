FROM gcc:12-bookworm AS build
RUN apt-get update && apt-get install -y --no-install-recommends default-libmysqlclient-dev pkg-config && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY server.c .
RUN gcc -Wall -Wextra -O2 server.c -o server -pthread $(pkg-config --cflags --libs mysqlclient)

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libmariadb3 && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/server .
EXPOSE 5001
CMD ["./server"]
