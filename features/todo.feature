Feature: Manage a to-do list
  Scenario: Add and remove a task
    Given the to-do app is running with an empty list
    When I add the task "Buy milk"
    Then the first task is "Buy milk"
    When I remove the first task
    Then the list is empty
