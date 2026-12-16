(set-logic QF_BV)
(assert (not (and true (= (_ bv16711680 32) (_ bv16711680 32)))))
(check-sat)
