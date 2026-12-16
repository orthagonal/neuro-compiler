(set-logic QF_BV)
(assert (not (and true (= (_ bv20 32) (_ bv20 32)))))
(check-sat)
