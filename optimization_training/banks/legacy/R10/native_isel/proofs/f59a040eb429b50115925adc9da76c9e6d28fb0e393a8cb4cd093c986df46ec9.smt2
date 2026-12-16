(set-logic QF_BV)
(assert (not (and true (= (_ bv16711680 64) (_ bv16711680 64)))))
(check-sat)
