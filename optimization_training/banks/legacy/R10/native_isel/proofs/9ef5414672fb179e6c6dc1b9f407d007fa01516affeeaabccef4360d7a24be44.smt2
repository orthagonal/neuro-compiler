(set-logic QF_BV)
(assert (not (and true (= (_ bv1 32) (_ bv1 32)))))
(check-sat)
