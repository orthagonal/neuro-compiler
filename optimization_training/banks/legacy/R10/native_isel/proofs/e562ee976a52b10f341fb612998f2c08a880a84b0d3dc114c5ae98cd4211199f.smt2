(set-logic QF_BV)
(assert (not (and true (= (_ bv7 32) (_ bv7 32)))))
(check-sat)
