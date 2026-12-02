COMPOSE ?= docker compose

.PHONY: build run

build:
	$(COMPOSE) build youbot-driver

run:
	$(COMPOSE) run --rm youbot-driver
