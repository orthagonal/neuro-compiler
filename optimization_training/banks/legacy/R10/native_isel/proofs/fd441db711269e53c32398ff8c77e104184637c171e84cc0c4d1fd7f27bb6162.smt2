(set-logic QF_BV)
(assert (not (and true (= (_ bv13 32) (_ bv13 32)))))
(check-sat)
