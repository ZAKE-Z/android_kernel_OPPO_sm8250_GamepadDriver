/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The two scoped lock types used by the upstream PlayStation driver. */
#ifndef _HID_PLAYSTATION_LOCKS_H
#define _HID_PLAYSTATION_LOCKS_H

#include <linux/mutex.h>
#include <linux/spinlock.h>

static inline struct mutex *ps_mutex_lock(struct mutex *lock)
{
	mutex_lock(lock);
	return lock;
}

static inline void ps_mutex_unlock(struct mutex **lock)
{
	mutex_unlock(*lock);
}

struct ps_irq_lock {
	spinlock_t *lock;
	unsigned long flags;
	bool entered;
};

static inline struct ps_irq_lock ps_irq_lock(spinlock_t *lock)
{
	struct ps_irq_lock guard = { .lock = lock };

	spin_lock_irqsave(lock, guard.flags);
	return guard;
}

static inline void ps_irq_unlock(struct ps_irq_lock *guard)
{
	spin_unlock_irqrestore(guard->lock, guard->flags);
}

#define guard(type) ps_guard_##type
#define ps_guard_mutex(lock)						\
	struct mutex *__ps_mutex __attribute__((cleanup(ps_mutex_unlock))) = \
		ps_mutex_lock(lock)
#define ps_guard_spinlock_irqsave(lock)					\
	struct ps_irq_lock __ps_irq __attribute__((cleanup(ps_irq_unlock))) = \
		ps_irq_lock(lock)
#define scoped_guard(type, lock) ps_scoped_guard_##type(lock)
#define ps_scoped_guard_spinlock_irqsave(lock)				\
	for (struct ps_irq_lock __ps_guard __attribute__((cleanup(ps_irq_unlock))) = \
			ps_irq_lock(lock); !__ps_guard.entered; __ps_guard.entered = true)

#endif
