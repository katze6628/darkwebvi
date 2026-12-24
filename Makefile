# Ransom.   make test   make preview   make release     (FB: a FruitBasket checkout; PS5_PAYLOAD_SDK for the console)
APP := ransom
APP_SRCS := money.c watch.c family.c market.c scene.c force.c people.c steps.c aftermath.c household.c memory.c words.c life.c car/spawn.c car/tune.c
FB ?= ../FruitBasket
export FB
APP_CFLAGS := -I.
APP_DEPS := money.h watch.h family.h market.h spots.h scene.h force.h people.h steps.h aftermath.h household.h memory.h words.h life.h build/papers.h car/spawn.h car/tune.h car/game.h car/partcats.h car/vehicles.h car/cave/cave.h cave/cave.h
APP_TEST := ransom-test
include $(FB)/sdk/app.mk
$(B)/app_gen.h: icon.png
WRAP := -Wl,--wrap=phone_code_alloc,--wrap=phone_code_write,--wrap=phone_code_status,--wrap=phone_sym,--wrap=phone_syms_ready,--wrap=usleep,--wrap=time
$(B)/papers.h: papers.py $(wildcard papers/*.png)
	@mkdir -p $(B)
	python3 papers.py $@
ransom-test: $(LAYOUT_OUTPUTS) $(B)/papers.h
	$(DESKTOP_CC) -std=gnu11 -g -O1 -fsanitize=undefined -fno-sanitize-recover -Wall -Wextra -Wno-unused-parameter -I$(RT) -I$(B) -I$(DESKTOP) $(APP_CFLAGS) -o $(B)/test $(DESKTOP)/phone.c app.c money.c watch.c family.c market.c scene.c force.c people.c steps.c aftermath.c household.c memory.c words.c life.c tests/car_fake.c tests/test.c $(WRAP) -lm -pthread
	./$(B)/test
.PHONY: ransom-test
