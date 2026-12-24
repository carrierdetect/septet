/* p9queue.c - insque(3)/remque(3) for ISODE under APE.
 *
 * tsap/tsaprovider.c and tsap/tp0ts.c thread their transport blocks and
 * write queues with the BSD queue primitives.  POSIX later put these in
 * <search.h>, but APE has neither the header nor the functions, so linking
 * anything that pulls in tsap fails with `str2qb: undefined: insque'.
 *
 * They operate on any structure whose first two members are a forward and
 * a backward pointer, which is how ISODE declares tsapblk and qbuf.  The
 * element type below exists only to name those two members; nothing casts
 * to it but this file.
 *
 * BSD's insque takes a null predecessor to mean "start a new list", and
 * this keeps that, though ISODE always passes a real one.
 *
 * Add p9queue.c to compat/Makefile's CFILES and p9queue.o to its OFILES.
 */

struct p9_qelem {
	struct p9_qelem	*q_forw;
	struct p9_qelem	*q_back;
};

void
insque(void *elem, void *prev)
{
	struct p9_qelem	*e = (struct p9_qelem *) elem;
	struct p9_qelem	*p = (struct p9_qelem *) prev;

	if (p == 0) {			/* a list of one */
		e->q_forw = e->q_back = 0;
		return;
	}

	e->q_forw = p->q_forw;
	e->q_back = p;
	if (p->q_forw != 0)
		p->q_forw->q_back = e;
	p->q_forw = e;
}

void
remque(void *elem)
{
	struct p9_qelem	*e = (struct p9_qelem *) elem;

	if (e->q_back != 0)
		e->q_back->q_forw = e->q_forw;
	if (e->q_forw != 0)
		e->q_forw->q_back = e->q_back;
	e->q_forw = e->q_back = 0;
}
