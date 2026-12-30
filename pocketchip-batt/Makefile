CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra
PREFIX ?= /usr

pocketchip-batt: src/pocketchip-batt.c src/alerts.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $<

test-alerts: src/pocketchip-batt.c src/alerts.h test/alerts.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ test/alerts.c

check: pocketchip-batt test-alerts
	sh test/check-alerts.sh
	sh test/run-tests.sh ./pocketchip-batt

coverage:
	$(MAKE) clean
	$(MAKE) CFLAGS="-O0 --coverage" check
	gcovr --filter src --fail-under-line 86

install: pocketchip-batt
	install -D -m 0755 pocketchip-batt $(DESTDIR)$(PREFIX)/sbin/pocketchip-batt

clean:
	rm -f pocketchip-batt test-alerts *.gcda *.gcno *.gcov

.PHONY: check coverage install clean
