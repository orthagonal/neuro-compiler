(set-logic QF_BV)
(assert (not (and true (= (_ bv16 64) (_ bv16 64)))))
(check-sat)
